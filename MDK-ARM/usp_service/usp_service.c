#include "usp_service.h"

#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define debug_Pin GPIO_PIN_0
#define debug_GPIO_Port GPIOB
#define debug_on() HAL_GPIO_WritePin(debug_GPIO_Port, debug_Pin, GPIO_PIN_SET)
#define debug_off() HAL_GPIO_WritePin(debug_GPIO_Port, debug_Pin, GPIO_PIN_RESET)

static TIM_HandleTypeDef *s_timebase_tim = NULL;
static TIM_HandleTypeDef *s_sample_tim = NULL;   // 保留接口兼容，当前版本不依赖采样定时器
static GPIO_TypeDef *s_sensor_port = NULL;
static uint16_t s_sensor_pin = 0;

static volatile USB_ServiceParam_t s_param = {
    .dart_block_length_m = 0.012f,
    .launch_angle_deg = 32.0f,
    .height_diff_m = 0.5f,
    .gravity = 9.80665f,

    .sample_period_us = 0U,      // 边沿直测版本不再使用
    .low_stable_us = 0U,         // 不再使用
    .high_stable_us = 0U,        // 不再使用
    .min_block_time_us = 500U,   // 
    .max_block_time_us = 2000U,
    .cooldown_ms = 500U,          // 测量不应期，太小可能因为误触发造成负载过大。
    .blocked_level = 1U          // 开始测量时，遮挡传感器，为上升沿，离开后，为下降沿。
};

static volatile USB_ServiceDebug_t s_dbg = {0};

static uint8_t usb_service_read_level(void)
{
    GPIO_PinState pin_state = HAL_GPIO_ReadPin(s_sensor_port, s_sensor_pin);
    return (pin_state == GPIO_PIN_SET) ? 1U : 0U;
}

static uint32_t usb_service_get_now_us(void)
{
    uint32_t ovf1;
    uint32_t ovf2;
    uint16_t cnt;

    do
    {
        ovf1 = s_dbg.tim2_overflow;
        cnt = __HAL_TIM_GET_COUNTER(s_timebase_tim);
        ovf2 = s_dbg.tim2_overflow;
    } while (ovf1 != ovf2);

    return (ovf1 * 65536UL) + (uint32_t)cnt;
}

static float usb_service_calc_distance(float velocity)
{
    float theta = s_param.launch_angle_deg * (float)M_PI / 180.0f;
    float v_sin = velocity * sinf(theta);
    float v_cos = velocity * cosf(theta);
    float discriminant = v_sin * v_sin + 2.0f * s_param.gravity * s_param.height_diff_m;

    if (discriminant <= 0.0f)
    {
        return 0.0f;
    }

    return v_cos * (v_sin + sqrtf(discriminant)) / s_param.gravity;
}

void USB_Service_Init(TIM_HandleTypeDef *timebase_tim,
                      TIM_HandleTypeDef *sample_tim,
                      GPIO_TypeDef *sensor_port,
                      uint16_t sensor_pin)
{
    s_timebase_tim = timebase_tim;
    s_sample_tim = sample_tim;
    s_sensor_port = sensor_port;
    s_sensor_pin = sensor_pin;

    USB_Service_Reset();
}

void USB_Service_Reset(void)
{
    uint8_t level = 1U;

    if (s_sensor_port != NULL)
    {
        level = usb_service_read_level();
    }

    __disable_irq();

    s_dbg.state = USB_SERVICE_IDLE;

    s_dbg.tim2_overflow = 0;
    s_dbg.now_us = 0;

    s_dbg.exti_count = 0;
    s_dbg.exti_accepted_count = 0;
    s_dbg.false_start_count = 0;
    s_dbg.release_bounce_count = 0;
    s_dbg.invalid_measure_count = 0;
    s_dbg.valid_measure_count = 0;

    s_dbg.pending_fall_us = 0;
    s_dbg.pending_rise_us = 0;
    s_dbg.start_us = 0;
    s_dbg.end_us = 0;
    s_dbg.last_block_time_us = 0;
    s_dbg.cooldown_until_ms = 0;

    s_dbg.current_level = level;
    s_dbg.result_ready = 0U;

    s_dbg.last_speed_mps = 0.0f;
    s_dbg.last_distance_m = 0.0f;

    __enable_irq();

    if (level)
    {
        debug_on();
    }
    else
    {
        debug_off();
    }
}

void USB_Service_EXTI_Callback(uint16_t gpio_pin)
{
    uint32_t now_ms;
    uint32_t now_us;
    uint32_t block_time_us;
    uint8_t level;

    if (gpio_pin != s_sensor_pin)
    {
        return;
    }

    s_dbg.exti_count++;

    if ((s_timebase_tim == NULL) || (s_sensor_port == NULL))
    {
        return;
    }

    now_ms = HAL_GetTick();

    if ((s_dbg.state == USB_SERVICE_COOLDOWN) &&
        ((int32_t)(now_ms - s_dbg.cooldown_until_ms) < 0))
    {
        return;
    }

    level = usb_service_read_level();
    now_us = usb_service_get_now_us();

    s_dbg.current_level = level;
    s_dbg.now_us = now_us;

    if (level)
    {
        debug_on();
    }
    else
    {
        debug_off();
    }

    switch (s_dbg.state)
    {
    case USB_SERVICE_IDLE:
        // 仅接受“进入遮挡态”的边沿：新传感器是上升沿开始
        if (level == s_param.blocked_level)
        {
            s_dbg.start_us = now_us;
            s_dbg.end_us = 0U;
            s_dbg.state = USB_SERVICE_MEASURING;
            s_dbg.exti_accepted_count++;
        }
        else
        {
            s_dbg.false_start_count++;
        }
        break;

    case USB_SERVICE_MEASURING:
        // 仅接受“离开遮挡态”的边沿：新传感器是下降沿结束
        if (level != s_param.blocked_level)
        {
            s_dbg.end_us = now_us;
            block_time_us = s_dbg.end_us - s_dbg.start_us;
            s_dbg.last_block_time_us = block_time_us;

            if ((block_time_us >= s_param.min_block_time_us) &&
                (block_time_us <= s_param.max_block_time_us))
            {
                s_dbg.last_speed_mps =
                    s_param.dart_block_length_m / ((float)block_time_us * 1e-6f);
                s_dbg.last_distance_m =
                    usb_service_calc_distance(s_dbg.last_speed_mps);
                s_dbg.result_ready = 1U;
                s_dbg.valid_measure_count++;
            }
            else
            {
                s_dbg.invalid_measure_count++;
            }

            s_dbg.cooldown_until_ms = HAL_GetTick() + s_param.cooldown_ms;
            s_dbg.state = USB_SERVICE_COOLDOWN;
            s_dbg.exti_accepted_count++;
        }
        else
        {
            // 如果在测量态里又收到一次同极性触发，记一下，便于调试
            s_dbg.release_bounce_count++;
        }
        break;

    case USB_SERVICE_COOLDOWN:
        // 前面已经挡掉 cooldown 未结束的情况；
        // 若走到这里，说明 cooldown 刚好结束，则重新进入 IDLE 再判一次
        s_dbg.state = USB_SERVICE_IDLE;

        if (level == s_param.blocked_level)
        {
            s_dbg.start_us = now_us;
            s_dbg.end_us = 0U;
            s_dbg.state = USB_SERVICE_MEASURING;
            s_dbg.exti_accepted_count++;
        }
        break;

    default:
        s_dbg.state = USB_SERVICE_IDLE;
        break;
    }
}

void USB_Service_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim == NULL)
    {
        return;
    }

    // timebase 定时器：扩展为 32bit 时间戳
    if ((s_timebase_tim != NULL) && (htim->Instance == s_timebase_tim->Instance))
    {
        s_dbg.tim2_overflow++;
        return;
    }

    // 采样定时器不再参与测边沿，但保留 cooldown 回收逻辑
    if (s_dbg.state == USB_SERVICE_COOLDOWN)
    {
        if ((int32_t)(HAL_GetTick() - s_dbg.cooldown_until_ms) >= 0)
        {
            s_dbg.state = USB_SERVICE_IDLE;
        }
    }

    (void)s_sample_tim;
}

void USB_Service_Task(void)
{
    if (s_dbg.state == USB_SERVICE_COOLDOWN)
    {
        if ((int32_t)(HAL_GetTick() - s_dbg.cooldown_until_ms) >= 0)
        {
            s_dbg.state = USB_SERVICE_IDLE;
        }
    }
}

uint8_t USB_Service_FetchResult(float *speed_mps,
                                float *distance_m,
                                uint32_t *block_time_us)
{
    uint8_t ready;

    __disable_irq();

    ready = s_dbg.result_ready;
    if (ready)
    {
        if (speed_mps != NULL)
        {
            *speed_mps = s_dbg.last_speed_mps;
        }

        if (distance_m != NULL)
        {
            *distance_m = s_dbg.last_distance_m;
        }

        if (block_time_us != NULL)
        {
            *block_time_us = s_dbg.last_block_time_us;
        }

        s_dbg.result_ready = 0U;
    }

    __enable_irq();

    return ready;
}

volatile USB_ServiceParam_t *USB_Service_Param(void)
{
    return &s_param;
}

volatile USB_ServiceDebug_t *USB_Service_Debug(void)
{
    return &s_dbg;
}