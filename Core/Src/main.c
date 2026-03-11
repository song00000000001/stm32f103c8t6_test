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
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
#define LED_Pin GPIO_PIN_13
#define LED_GPIO_Port GPIOC

#define led_on HAL_GPIO_WritePin(LED_GPIO_Port,LED_Pin,GPIO_PIN_RESET)
#define led_off HAL_GPIO_WritePin(LED_GPIO_Port,LED_Pin,GPIO_PIN_SET)


// 测速相关变量
uint32_t capture_val1 = 0;   // 传感器A触发时刻
uint32_t capture_val2 = 0;   // 传感器B触发时刻
uint16_t overflow_count = 0; // 记录溢出次数
volatile uint8_t  state = 0;          // 0:等待A, 1:等待B, 2:计算中

const float DISTANCE = 0.02f; // 传感器间距 (2cm = 0.02m)

#include <stdio.h>
#include <rt_sys.h>

/* 1. 声明禁用半主机模式 */
__asm(".global __use_no_semihosting\n\t");

/* 2. 补齐链接器报错的 _ttywrch */
// 当程序发生某些严重错误需要向控制台输出字符时，标准库会调用它
void _ttywrch(int ch) {
    char c = (char)ch;
    HAL_UART_Transmit(&huart1, (uint8_t *)&c, 1, 0xFFFF);
}

/* 3. 补齐 _sys_exit 以防止报错 */
void _sys_exit(int return_code) {
    while (1); 
}

/* 4. 如果报错继续，补齐其他文件接口桩函数 */
FILEHANDLE _sys_open(const char *name, int openmode) { return 0; }
int _sys_close(FILEHANDLE fh) { return 0; }
int _sys_write(FILEHANDLE fh, const unsigned char *buf, unsigned int len, int mode) { return 0; }
int _sys_read(FILEHANDLE fh, unsigned char *buf, unsigned int len, int mode) { return 0; }
int _sys_istty(FILEHANDLE fh) { return 0; }
int _sys_seek(FILEHANDLE fh, long pos) { return 0; }
long _sys_flen(FILEHANDLE fh) { return 0; }

/* 5. 你的串口重定向函数 */
int fputc(int ch, FILE *f) {
    HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, 0xFFFF);
    return ch;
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
  MX_TIM2_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  led_off;
  // 启动定时器中断和输入捕获
  HAL_TIM_Base_Start_IT(&htim2);              // 开启溢出中断
  HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1); // 开启通道1捕获
  HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_2); // 开启通道2捕获
   printf("RM Dart Velocity Meter Ready!\r\n");
  while (1)
  {
    long long total_ticks = ((long long)overflow_count * 65536) + (long long)capture_val2 - (long long)capture_val1;
    /*    
    if(total_ticks>=100000){//超时100000us=100ms，认为测量失败，重置状态
        state = 0;
        overflow_count = 0;
        __HAL_TIM_SET_COUNTER(&htim2, 0);
    }     */
    if (state == 2) {
        // 计算时间差 (单位: us, 因为 PSC=71)
        // 总计数 = 溢出次数 * 65536 + (末时刻 - 初时刻)
   
        if (total_ticks > 0) {
            float time_s = (float)total_ticks / 1000000.0f; // 转换为秒
            float speed = DISTANCE / time_s;               // v = d / t
            
            printf("Time: %lld us | Speed: %.2f m/s\r\n", total_ticks, speed);
        }

        // 重置状态，准备下一次测量
        state = 0;
        overflow_count = 0;
        __HAL_TIM_SET_COUNTER(&htim2, 0); // 计数器清零
      }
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
}

/* USER CODE BEGIN 4 */
/* 定时器回调函数：处理捕获和溢出 */
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance == TIM2) {
        if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1) {
            if (state == 0) {
                capture_val1 = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
                overflow_count = 0; // 从此刻开始记录溢出
                state = 1;
            }
        } 
        else if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_2) {
            if (state == 1) {
                capture_val2 = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2);
                state = 2; // 触发主循环中的计算
            }
        }
    }
}

/* 溢出回调函数：处理 16 位定时器跑满的情况 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance == TIM2) {
        if (state == 1) {
            overflow_count++; // 仅在 A 已触发、B 未触发期间累加
        }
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
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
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
