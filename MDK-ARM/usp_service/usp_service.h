#pragma once

#include "main.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    USB_SERVICE_IDLE = 0,
    USB_SERVICE_MEASURING,
    USB_SERVICE_COOLDOWN
} USB_ServiceState_t;

typedef struct
{
    float dart_block_length_m;
    float launch_angle_deg;
    float height_diff_m;
    float gravity;

    uint32_t sample_period_us;   // 保留字段，当前边沿直测版本不再依赖它
    uint32_t low_stable_us;      // 保留字段，当前版本不再使用
    uint32_t high_stable_us;     // 保留字段，当前版本不再使用
    uint32_t min_block_time_us;
    uint32_t max_block_time_us;
    uint32_t cooldown_ms;

    uint8_t blocked_level;       // 新传感器：遮挡态为高电平时设为 1
} USB_ServiceParam_t;

typedef struct
{
    volatile USB_ServiceState_t state;

    volatile uint32_t tim2_overflow;
    volatile uint32_t now_us;

    volatile uint32_t exti_count;
    volatile uint32_t exti_accepted_count;
    volatile uint32_t false_start_count;
    volatile uint32_t release_bounce_count;
    volatile uint32_t invalid_measure_count;
    volatile uint32_t valid_measure_count;

    volatile uint32_t pending_fall_us;   // 保留兼容，当前版本不使用
    volatile uint32_t pending_rise_us;   // 保留兼容，当前版本不使用
    volatile uint32_t start_us;
    volatile uint32_t end_us;
    volatile uint32_t last_block_time_us;
    volatile uint32_t cooldown_until_ms;

    volatile uint8_t current_level;
    volatile uint8_t result_ready;

    volatile float last_speed_mps;
    volatile float last_distance_m;
} USB_ServiceDebug_t;

void USB_Service_Init(TIM_HandleTypeDef *timebase_tim,
                      TIM_HandleTypeDef *sample_tim,
                      GPIO_TypeDef *sensor_port,
                      uint16_t sensor_pin);

void USB_Service_Reset(void);
void USB_Service_EXTI_Callback(uint16_t gpio_pin);
void USB_Service_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim);
void USB_Service_Task(void);

uint8_t USB_Service_FetchResult(float *speed_mps, float *distance_m, uint32_t *block_time_us);
volatile USB_ServiceParam_t *USB_Service_Param(void);
volatile USB_ServiceDebug_t *USB_Service_Debug(void);

#ifdef __cplusplus
}
#endif