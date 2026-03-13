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
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define ledon() HAL_GPIO_WritePin(led_board_GPIO_Port,led_board_Pin,GPIO_PIN_RESET)
#define ledoff() HAL_GPIO_WritePin(led_board_GPIO_Port,led_board_Pin,GPIO_PIN_SET)
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
#include <math.h>

#define G 9.80665f
#define LAUNCH_ANGLE_DEG 32.0f
#define HEIGHT_DIFF 0.5f   // 出仓比落点高0.5m
#define M_PI 3.141592654
float dart_distance(float velocity)
{
    float theta = LAUNCH_ANGLE_DEG * M_PI / 180.0f;

    float v_sin = velocity * sinf(theta);
    float v_cos = velocity * cosf(theta);

    float discriminant = v_sin * v_sin + 2.0f * G * HEIGHT_DIFF;

    if(discriminant <= 0)
        return 0;

    float t = (v_sin + sqrtf(discriminant)) / G;

    float distance = v_cos * t;

    return distance;
}
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
volatile uint16_t capture_StartCnt = 0;
volatile uint16_t capture_EndCnt = 0;
volatile uint32_t overflow_Count = 0;

volatile uint8_t measuring = 0;       // 已进入遮挡，等待离开
volatile uint8_t measure_Done = 0;    // 一次测量完成
volatile uint32_t cooldown_UntilTick = 0;

#define DART_BLOCK_LENGTH_M      0.068f   // 飞镖“有效遮挡长度”，先用 0.068m，后续建议实测标定
#define MEASURE_COOLDOWN_MS      500U     // 一次测完后不应期
#define MIN_BLOCK_TIME_US        20U     // 小于这个值视为毛刺/误触发
#define MAX_BLOCK_TIME_US     1000000U     // 大于这个值视为无效


#define SPEED_SENSOR_GPIO_Port   GPIOA
#define SPEED_SENSOR_Pin         GPIO_PIN_0
/* USER CODE END PV */


/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
static void reset_SpeedMeasure(void)
{
    __disable_irq();
    capture_StartCnt = 0;
    capture_EndCnt = 0;
    overflow_Count = 0;
    measuring = 0;
    measure_Done = 0;
    __enable_irq();
}

void speed_Calculate(void)
{
    if (!measure_Done)
        return;

    uint16_t startCnt, endCnt;
    uint32_t ovf;
    uint32_t blockTimeUs;

    __disable_irq();
    startCnt = capture_StartCnt;
    endCnt = capture_EndCnt;
    ovf = overflow_Count;
    measure_Done = 0;
    __enable_irq();

    if (endCnt >= startCnt)
    {
        blockTimeUs = endCnt - startCnt;
    }
    else
    {
        blockTimeUs = (0x10000UL - startCnt) + endCnt;
    }

    blockTimeUs += ovf * 65536UL;

    if (blockTimeUs < MIN_BLOCK_TIME_US || blockTimeUs > MAX_BLOCK_TIME_US)
    {
        my_printf("Invalid pulse width: %lu us\r\n", blockTimeUs);
        return;
    }

    float speed = DART_BLOCK_LENGTH_M / (blockTimeUs * 1e-6f);
    float distance = dart_distance(speed);

    my_printf("BlockTime: %lu us, Speed: %.6f m/s, Distance: %.6f m\r\n",
              blockTimeUs, speed, distance);

    oled_showString(0, 0,  (uint8_t *)"v:", 16, 1);
    oled_showFloat(16, 0, speed, 3, 6, 16, 1);

    oled_showString(0, 16, (uint8_t *)"t:", 16, 1);
    oled_showFloat(16, 16, (float)blockTimeUs, 10, 0, 16, 1);

    oled_showString(0, 32, (uint8_t *)"d:", 16, 1);
    oled_showFloat(16, 32, distance, 3, 3, 16, 1);

    oled_refresh();
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin != SPEED_SENSOR_Pin)
        return;

    uint32_t nowTick = HAL_GetTick();

    /* 不应期内直接忽略 */
    if ((int32_t)(nowTick - cooldown_UntilTick) < 0)
        return;

    uint16_t nowCnt = __HAL_TIM_GET_COUNTER(&htim2);
    GPIO_PinState pinState = HAL_GPIO_ReadPin(SPEED_SENSOR_GPIO_Port, SPEED_SENSOR_Pin);

    /* 假设：无遮挡=高电平，遮挡=低电平
       所以：
       下降沿后当前读到低电平 => 进入遮挡
       上升沿后当前读到高电平 => 离开遮挡
    */

    if (pinState == GPIO_PIN_RESET)
    {
        /* 进入遮挡：重新开始一次测量 */
        capture_StartCnt = nowCnt;
        overflow_Count = 0;
        measuring = 1;
        measure_Done = 0;
    }
    else
    {
        /* 离开遮挡：结束测量 */
        if (measuring)
        {
            capture_EndCnt = nowCnt;
            measuring = 0;
            measure_Done = 1;
            cooldown_UntilTick = HAL_GetTick() + MEASURE_COOLDOWN_MS;
        }
    }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2)
    {
        if (measuring)
        {
            overflow_Count++;
        }
    }
}
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

     // 启动 TIM2 作为自由运行计时器
    HAL_TIM_Base_Start_IT(&htim2);

    //1.点亮板载led
    //ledon();
    ledoff();
    //2.配置呼吸灯
    //led_init();
        
	//3.串口
	ble_Init();	
	my_printf("RM Dart Velocity Meter Ready!\r\n");
	//4.oled
	oled_Init();
	oled_showString(0,48,(uint8_t *)"speedtest",16,1);
	oled_refresh();
		
    while (1)
    {
		speed_Calculate();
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

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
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
