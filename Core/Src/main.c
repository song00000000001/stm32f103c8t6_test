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
#define debug_Pin GPIO_PIN_0
#define debug_GPIO_Port GPIOB
#define debug_on() HAL_GPIO_WritePin(debug_GPIO_Port,debug_Pin,GPIO_PIN_SET)
#define debug_off() HAL_GPIO_WritePin(debug_GPIO_Port,debug_Pin,GPIO_PIN_RESET)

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
//定义测速器状态枚举
typedef enum
{
    CAPTURE_IDLE = 0,
    CAPTURE_WAIT_SECOND,
    CAPTURE_DONE,
    CAPTURE_COOLDOWN
} capture_StateTypeDef;

typedef enum
{
    DIR_NONE = 0,
    DIR_CH1_TO_CH2,
    DIR_CH2_TO_CH1
} speed_DirectionTypeDef;

volatile capture_StateTypeDef capture_State = CAPTURE_IDLE;
volatile speed_DirectionTypeDef speed_Direction = DIR_NONE;

volatile uint16_t capture_Buf[2] = {0};   // [0]=first, [1]=second
volatile uint16_t overflow_Count = 0;     // 溢出计数器

volatile uint32_t measure_StartTick = 0;  // 第一沿到来时的ms时间戳
volatile uint32_t cooldown_UntilTick = 0; // 不应期结束时刻

#define SENSOR_DISTANCE_M        0.068f      // 两传感器间距：0.068m
#define MEASURE_COOLDOWN_MS      1000U     // 测速完成后不响应
#define MEASURE_TIMEOUT_MS       1000U      // 等待第二传感器超时，超时作废
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
//测速状态机实现
static void reset_CaptureState(void)
{
    __disable_irq();
    capture_State = CAPTURE_IDLE;
    speed_Direction = DIR_NONE;
    capture_Buf[0] = 0;
    capture_Buf[1] = 0;
    overflow_Count = 0;
    measure_StartTick = 0;
    __enable_irq();
}
void speed_Calculate(void)
{
    // 1. 等待第二个传感器超时，则本次作废
    if (capture_State == CAPTURE_WAIT_SECOND)
    {
        if ((HAL_GetTick() - measure_StartTick) > MEASURE_TIMEOUT_MS)
        {
            reset_CaptureState();
        }
        return;
    }

    // 2. 测速完成，读取并计算
    if (capture_State == CAPTURE_DONE)
    {
        uint16_t first = 0, second = 0, overflow_t = 0;
        speed_DirectionTypeDef dir = DIR_NONE;

        __disable_irq();
        first = capture_Buf[0];
        second = capture_Buf[1];
        overflow_t = overflow_Count;
        dir = speed_Direction;

        // 进入不应期
        capture_State = CAPTURE_COOLDOWN;
        cooldown_UntilTick = HAL_GetTick() + MEASURE_COOLDOWN_MS;
        __enable_irq();

        uint32_t timeDiff;
        if (second >= first)
        {
            timeDiff = second - first;
        }
        else
        {
            timeDiff = (0x10000UL - first) + second;   // 65536
        }

        timeDiff += ((uint32_t)overflow_t * 65536UL);

        if (timeDiff == 0)
        {
            return;
        }

        float speed = SENSOR_DISTANCE_M / (timeDiff * 1e-6f);
        float distance = dart_distance(speed);
        // 反向给负号，或者你也可以单独显示方向字符串
        if (dir == DIR_CH2_TO_CH1)
        {
            speed = -speed;
        }
        my_printf("Time: %lu us,Speed: %.6f m/s,Distance: %.6f\r\n",
          timeDiff,
          speed,
          distance
        );

        oled_showString(0, 0, (uint8_t *)"v:", 16, 1);
        oled_showFloat(16, 0, speed, 3, 6, 16, 1);
        oled_showString(0, 16,  (uint8_t *)"t:", 16, 1);
        oled_showFloat(16, 16,  (float)timeDiff, 10, 0, 16, 1);
        oled_showString(0, 32,  (uint8_t *)"d:", 16, 1);
        oled_showFloat(16, 32,  (float)distance, 3, 3, 16, 1);
        oled_refresh();
        return;
    }

    // 3. 不应期结束，恢复空闲
    if (capture_State == CAPTURE_COOLDOWN)
    {
        if ((int32_t)(HAL_GetTick() - cooldown_UntilTick) >= 0)
        {
            reset_CaptureState();
        }
    }
}
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance != TIM2)
        return;

    uint32_t nowTick = HAL_GetTick();

    // 1. 不应期内直接忽略所有触发
    if (capture_State == CAPTURE_COOLDOWN)
    {
        if ((int32_t)(nowTick - cooldown_UntilTick) < 0)
        {
            return;
        }
        else
        {
            reset_CaptureState();
        }
    }

    // 2. 空闲状态：谁先到就记录谁，决定方向
    if (capture_State == CAPTURE_IDLE)
    {
        if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1)
        {
            capture_Buf[0] = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
            speed_Direction = DIR_CH1_TO_CH2;
            overflow_Count = 0;
            measure_StartTick = nowTick;
            capture_State = CAPTURE_WAIT_SECOND;
            debug_on();
        }
        else if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_2)
        {
            capture_Buf[0] = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2);
            speed_Direction = DIR_CH2_TO_CH1;
            overflow_Count = 0;
            measure_StartTick = nowTick;
            capture_State = CAPTURE_WAIT_SECOND;
            debug_on();
        }
        return;
    }

    // 3. 等待第二个传感器：只接受“另一侧”的通道
    if (capture_State == CAPTURE_WAIT_SECOND)
    {
        if ((speed_Direction == DIR_CH1_TO_CH2) &&
            (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_2))
        {
            capture_Buf[1] = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2);
            capture_State = CAPTURE_DONE;
            debug_off();
        }
        else if ((speed_Direction == DIR_CH2_TO_CH1) &&
                 (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1))
        {
            capture_Buf[1] = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
            capture_State = CAPTURE_DONE;
            debug_off();
        }
        else
        {
            // 同一个传感器重复触发，重置状态
            reset_CaptureState();
            debug_off();
        }
    }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2)
    {
        if (capture_State == CAPTURE_WAIT_SECOND)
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
  MX_USART1_UART_Init();
  MX_TIM2_Init();
  MX_SPI1_Init();
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

  // 启动定时器中断和输入捕获
  HAL_TIM_Base_Start_IT(&htim2);              // 开启溢出中断
  HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1); // 开启通道1捕获
  HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_2); // 开启通道2捕获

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
