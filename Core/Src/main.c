/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "dma.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ble.h"
#include "oled.h"
#include "breathing_led.h"
#include <math.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum
{
    SPEED_STATE_IDLE = 0,
    SPEED_STATE_MEASURING,
    SPEED_STATE_COOLDOWN
} SpeedState_t;

typedef struct
{
    float dart_BlockLength_m;      /* 飞镖等效遮挡长度 */
    uint32_t edge_Stable_us;       /* 候选边沿保持稳定这么久才认定有效 */
    uint32_t irq_Guard_us;         /* 两次EXTI间隔小于该值则忽略 */
    uint32_t min_BlockTime_us;     /* 最短有效遮挡时间 */
    uint32_t max_BlockTime_us;     /* 最长有效遮挡时间 */
    uint32_t measure_Cooldown_ms;  /* 一次测量完成后的不应期 */
    uint8_t blocked_Level;         /* 遮挡电平：0=低电平遮挡，1=高电平遮挡 */
} SpeedMeasureParam_t;

typedef struct
{
    volatile SpeedState_t state;

    volatile uint32_t timer_OverflowCount; /* TIM2 总溢出计数，便于观察 */
    volatile uint32_t last_IrqUs;
    volatile uint32_t cooldown_UntilMs;

    volatile uint8_t pending_Valid;
    volatile uint8_t pending_Level;
    volatile uint32_t pending_Us;

    volatile uint32_t start_Us;
    volatile uint32_t end_Us;
    volatile uint32_t last_BlockTimeUs;

    volatile uint8_t result_Ready;
    volatile float last_Speed;
    volatile float last_Distance;

    volatile uint32_t irq_Count;
    volatile uint32_t irq_Ignored_Guard;
    volatile uint32_t edge_Confirm_Count;
    volatile uint32_t edge_Reject_Count;
    volatile uint32_t invalid_Measure_Count;

    volatile uint8_t last_PinLevel;
} SpeedMeasureDebug_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define ledon() HAL_GPIO_WritePin(led_board_GPIO_Port, led_board_Pin, GPIO_PIN_RESET)
#define ledoff() HAL_GPIO_WritePin(led_board_GPIO_Port, led_board_Pin, GPIO_PIN_SET)
#define ledtoggle() HAL_GPIO_TogglePin(led_board_GPIO_Port, led_board_Pin)

#define G 9.80665f
#define LAUNCH_ANGLE_DEG 32.0f
#define HEIGHT_DIFF 0.5f
#ifndef M_PI
#define M_PI 3.141592654f
#endif

/* 按你的实际传感器引脚修改 */
#define SPEED_SENSOR_GPIO_Port   GPIOA
#define SPEED_SENSOR_Pin         GPIO_PIN_0
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
volatile SpeedMeasureParam_t gSpeedParam =
{
    .dart_BlockLength_m   = 0.068f,
    .edge_Stable_us       = 3000U,
    .irq_Guard_us         = 500U,
    .min_BlockTime_us     = 2000U,
    .max_BlockTime_us     = 1000000U,
    .measure_Cooldown_ms  = 300U,
    .blocked_Level        = 0U
};

volatile SpeedMeasureDebug_t gSpeedDbg =
{
    .state = SPEED_STATE_IDLE
};
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
static float dart_distance(float velocity);
static uint32_t speed_GetNowUs(void);
static void speed_ResetToIdle(void);
static void speed_ProcessPendingEdge(void);
static void speed_ProcessResult(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static float dart_distance(float velocity)
{
    float theta = LAUNCH_ANGLE_DEG * M_PI / 180.0f;
    float v_sin = velocity * sinf(theta);
    float v_cos = velocity * cosf(theta);
    float discriminant = v_sin * v_sin + 2.0f * G * HEIGHT_DIFF;

    if (discriminant <= 0.0f)
    {
        return 0.0f;
    }

    return v_cos * ((v_sin + sqrtf(discriminant)) / G);
}

/*
 * TIM2 必须配置成 1MHz 自由运行计数：
 * 例如 72MHz 时钟下，PSC = 71，ARR = 65535。
 * 这样 CNT 每跳一次就是 1us。
 */
static uint32_t speed_GetNowUs(void)
{
    uint32_t ovf1;
    uint32_t ovf2;
    uint16_t cnt;

    do
    {
        ovf1 = gSpeedDbg.timer_OverflowCount;
        cnt = __HAL_TIM_GET_COUNTER(&htim2);
        ovf2 = gSpeedDbg.timer_OverflowCount;
    } while (ovf1 != ovf2);

    return (ovf1 << 16) + cnt;
}

static void speed_ResetToIdle(void)
{
    __disable_irq();
    gSpeedDbg.state = SPEED_STATE_IDLE;
    gSpeedDbg.pending_Valid = 0U;
    gSpeedDbg.start_Us = 0U;
    gSpeedDbg.end_Us = 0U;
    gSpeedDbg.last_BlockTimeUs = 0U;
    gSpeedDbg.result_Ready = 0U;
    __enable_irq();
}

static void speed_ProcessPendingEdge(void)
{
    if (gSpeedDbg.pending_Valid == 0U)
    {
        if ((gSpeedDbg.state == SPEED_STATE_COOLDOWN) &&
            ((int32_t)(HAL_GetTick() - gSpeedDbg.cooldown_UntilMs) >= 0))
        {
            gSpeedDbg.state = SPEED_STATE_IDLE;
        }
        return;
    }

    uint32_t nowUs = speed_GetNowUs();
    uint32_t pendingUs = gSpeedDbg.pending_Us;

    if ((nowUs - pendingUs) < gSpeedParam.edge_Stable_us)
    {
        return;
    }

    GPIO_PinState pinState = HAL_GPIO_ReadPin(SPEED_SENSOR_GPIO_Port, SPEED_SENSOR_Pin);
    uint8_t stableLevel = (pinState == GPIO_PIN_SET) ? 1U : 0U;
    gSpeedDbg.last_PinLevel = stableLevel;

    if (stableLevel != gSpeedDbg.pending_Level)
    {
        gSpeedDbg.pending_Valid = 0U;
        gSpeedDbg.edge_Reject_Count++;
        return;
    }

    gSpeedDbg.pending_Valid = 0U;
    gSpeedDbg.edge_Confirm_Count++;

    if (gSpeedDbg.state == SPEED_STATE_COOLDOWN)
    {
        return;
    }

    if (gSpeedDbg.state == SPEED_STATE_IDLE)
    {
        if (stableLevel == gSpeedParam.blocked_Level)
        {
            gSpeedDbg.start_Us = pendingUs;
            gSpeedDbg.end_Us = 0U;
            gSpeedDbg.result_Ready = 0U;
            gSpeedDbg.state = SPEED_STATE_MEASURING;
        }
        return;
    }

    if (gSpeedDbg.state == SPEED_STATE_MEASURING)
    {
        if (stableLevel != gSpeedParam.blocked_Level)
        {
            uint32_t blockTimeUs;

            gSpeedDbg.end_Us = pendingUs;
            blockTimeUs = gSpeedDbg.end_Us - gSpeedDbg.start_Us;
            gSpeedDbg.last_BlockTimeUs = blockTimeUs;

            if ((blockTimeUs >= gSpeedParam.min_BlockTime_us) &&
                (blockTimeUs <= gSpeedParam.max_BlockTime_us))
            {
                gSpeedDbg.last_Speed = gSpeedParam.dart_BlockLength_m / (blockTimeUs * 1e-6f);
                gSpeedDbg.last_Distance = dart_distance(gSpeedDbg.last_Speed);
                gSpeedDbg.result_Ready = 1U;
            }
            else
            {
                gSpeedDbg.invalid_Measure_Count++;
                gSpeedDbg.result_Ready = 0U;
            }

            gSpeedDbg.state = SPEED_STATE_COOLDOWN;
            gSpeedDbg.cooldown_UntilMs = HAL_GetTick() + gSpeedParam.measure_Cooldown_ms;
        }
    }
}

static void speed_ProcessResult(void)
{
    if (gSpeedDbg.result_Ready == 0U)
    {
        return;
    }

    __disable_irq();
    uint32_t blockTimeUs = gSpeedDbg.last_BlockTimeUs;
    float speed = gSpeedDbg.last_Speed;
    float distance = gSpeedDbg.last_Distance;
    gSpeedDbg.result_Ready = 0U;
    __enable_irq();

    my_printf("BlockTime: %lu us, Speed: %.6f m/s, Distance: %.6f m\r\n",
              blockTimeUs, speed, distance);

    oled_showString(0, 0, (uint8_t *)"v:", 16, 1);
    oled_showFloat(16, 0, speed, 3, 6, 16, 1);

    oled_showString(0, 16, (uint8_t *)"t:", 16, 1);
    oled_showFloat(16, 16, (float)blockTimeUs, 10, 0, 16, 1);

    oled_showString(0, 32, (uint8_t *)"d:", 16, 1);
    oled_showFloat(16, 32, distance, 3, 3, 16, 1);

    oled_refresh();
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_TIM1_Init();
  MX_USART1_UART_Init();
  MX_TIM4_Init();
  MX_TIM2_Init();
  MX_SPI1_Init();
  /* USER CODE BEGIN 2 */
  HAL_TIM_Base_Start_IT(&htim2);

  ledoff();
  ble_Init();
  my_printf("RM Dart Velocity Meter Ready!\r\n");

  oled_Init();
  oled_showString(0, 48, (uint8_t *)"speedtest", 16, 1);
  oled_refresh();

  gSpeedDbg.last_PinLevel = (HAL_GPIO_ReadPin(SPEED_SENSOR_GPIO_Port, SPEED_SENSOR_Pin) == GPIO_PIN_SET) ? 1U : 0U;
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    speed_ProcessPendingEdge();
    speed_ProcessResult();
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }

  /** Enables the Clock Security System
  */
  HAL_RCC_EnableCSS();
}

/* USER CODE BEGIN 4 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin != SPEED_SENSOR_Pin)
    {
        return;
    }

    gSpeedDbg.irq_Count++;

    if ((gSpeedDbg.state == SPEED_STATE_COOLDOWN) &&
        ((int32_t)(HAL_GetTick() - gSpeedDbg.cooldown_UntilMs) < 0))
    {
        return;
    }

    uint32_t nowUs = speed_GetNowUs();

    if ((gSpeedDbg.last_IrqUs != 0U) &&
        ((nowUs - gSpeedDbg.last_IrqUs) < gSpeedParam.irq_Guard_us))
    {
        gSpeedDbg.irq_Ignored_Guard++;
        return;
    }

    gSpeedDbg.last_IrqUs = nowUs;
    gSpeedDbg.last_PinLevel = (HAL_GPIO_ReadPin(SPEED_SENSOR_GPIO_Port, SPEED_SENSOR_Pin) == GPIO_PIN_SET) ? 1U : 0U;

    gSpeedDbg.pending_Us = nowUs;
    gSpeedDbg.pending_Level = gSpeedDbg.last_PinLevel;
    gSpeedDbg.pending_Valid = 1U;
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2)
    {
        gSpeedDbg.timer_OverflowCount++;
        //ledtoggle();
    }
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
