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

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
//定义测速器状态枚举
typedef enum {idle,start_record,stop_record} capture_StateTypeDef;
volatile capture_StateTypeDef capture_State=idle;
volatile uint16_t capture_Buf[2];
volatile uint16_t overflow_Count=0;//溢出计数器
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
//测速状态机实现
void speed_Calculate(void)
{
    if(capture_State == stop_record) {

        //临界区数据保护      
        //关中断，防止在计算过程中被新的捕获事件打断
        __disable_irq();
        uint16_t start = capture_Buf[0];
        uint16_t stop = capture_Buf[1];
        uint16_t overflow_t = overflow_Count;
        overflow_Count = 0;
        //开中断，允许新的捕获事件
			  __enable_irq();

        // if(overflow_t > 100) { //如果溢出次数过多，说明测量数据不可靠，直接丢弃
        //   __disable_irq();
        //   capture_State = idle;
        //   overflow_Count = 0;
        //   __enable_irq();
        //   return;
        // }

        // 计算时间差，考虑定时器溢出
        uint32_t timeDiff;
        if(stop >= start) {
            timeDiff = stop - start;
        } 
        else {
            timeDiff = (0xFFFF - start) + stop + 1;
        }
        timeDiff+=(overflow_t*65535);
        overflow_t = 0; //重置溢出计数器

        float speed = 0.1f / (timeDiff * 1e-6f); // 假设测量距离为0.1米，定时器单位为微秒
        // 在OLED上显示
        oled_showString(0,0,(uint8_t *)"t:",16,1);
        oled_showString(0,16,(uint8_t *)"v:",16,1);
        oled_showFloat(16,0,(float)timeDiff,8,0,16,1);
        oled_showFloat(16,16,speed,3,3,16,1);
        oled_refresh();
        my_printf("Time: %lu us, Speed: %.3f m/s\r\n", timeDiff, speed);
        
        __disable_irq();
        capture_State = idle;
        __enable_irq();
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

  // 启动定时器中断和输入捕获
  HAL_TIM_Base_Start_IT(&htim2);              // 开启溢出中断
  HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1); // 开启通道1捕获
  HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_2); // 开启通道2捕获

  //1.点亮板载led
  ledon();
 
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

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
	
	if(TIM2 == htim->Instance)
	{
    if(htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1) //如果是通道1触发的中断
    {
      if(capture_State == idle) //如果当前状态是空闲
      {
        capture_Buf[0] = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1); //读取通道1的捕获值
        capture_State = start_record; //更新状态为开始记录
      }

    }
    else if(htim->Channel == HAL_TIM_ACTIVE_CHANNEL_2) //如果是通道2触发的中断
    {
      if(capture_State == start_record) //如果当前状态是开始记录
      {
        capture_Buf[1] = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2); //读取通道2的捕获值
        capture_State = stop_record; //更新状态为停止记录
      }
      
    }
	}
}

//定时器溢出中断回调函数
//溢出时间计算，定时器周期1us，ARR=65535，所以溢出时间为65536us，即65.536ms。
//假设测量距离在3cm到10cm，则最低速度约为3cm/65.536ms=0.0457m/s，最高速度约为10cm/65.536ms=0.1526m/s。
//实际最高速度在25m/s以下，则该定时器周期下死区和数据的比值是5cm/25m/s/1us=2000次计数，精度尚满足需求。
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if(htim->Instance == TIM2) {
        if(capture_State == start_record) {
            overflow_Count++; //每次溢出，增加溢出计数器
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
