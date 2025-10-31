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
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ble.h"
#include "oled.h"
#include "motor.h"
#include "encoder.h"
#include "pid.h"
#include "tim_self.h"

#include <stdbool.h>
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
  MX_USART1_UART_Init();
  MX_I2C1_Init();
  MX_TIM4_Init();
  MX_TIM1_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

	//1.电机
	Motor_init();
	Encoder_Init();
	pid_init();
	
	//2.串口
	ble_Init();	
	
	//3.oled
	oled_Init();
	
	//4.任务计时器
	tim3_init();
	int16_t counter_num=0;
  while (1)
  {
		// 任务1: 每1ms触发一次编码器读取 (1kHz)	
		//执行时间459ns
		/*
		执行频率严重失真,每100ms出现17个左右脉冲,每个脉冲宽度都是459ns左右没什么问题。
		但是每个脉冲之间的间距从600us到1.94ms不等,
		而且脉冲连续出现在100ms开头,即脉冲串只分布在0~20ms范围内，20ms~100ms范围无分布
		*/
		if(task_flags.request_encorder_read){
			HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_12);
			counter_num=  (int16_t)__HAL_TIM_GET_COUNTER(EN1_TIM);
			task_flags.request_encorder_read=false;
			HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_12);
		}
		
		// 任务2: 每2ms运行一次PID计算 (500Hz)
		//执行时间1.42ms
		/*
		执行频率严重失真,和任务1如出一辙：
		每100ms出现9或10个脉冲,每个脉冲宽度都是459ns左右没什么问题。
		每个脉冲之间的间距从2ms到3.04ms不等,比任务1要好一点，只有第一个脉冲和第二个脉冲是3.04ms间隔，后面的都是2ms左右。
		脉冲连续出现在100ms开头,即脉冲串只分布在0~20ms范围内，20ms~100ms范围无分布
		*/
		if(task_flags.run_pid_loop){
			HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_11);
			if(ANGLE_PID)
			{
				pid_angle.now =  (float)counter_num*angle_pulze_rate;
				Motor_run(pid_cal_pos(&pid_angle));
				//vofa_send(3,(float)pid_angle.target,(float)pid_angle.now,(float)(pid_angle.now-pid_angle.target));	
			}
			else{
				Motor_run(0);
			}  
			task_flags.run_pid_loop=false;
			HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_11);
		}
		
		// 任务3: 每100ms更新一次OLED (10Hz)
		//执行时间79.54ms,
		/*
		执行频率稳定10hz
		*/
		if(task_flags.update_oled){
			HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_10);
			oled_showString(0,0,uart1_buf,16,1);
			
			oled_showFloat(0,16,pid_angle.Kp,2,2,16,1);
			oled_showFloat(7*8,16,pid_angle.Ki,2,2,16,1);
		
			oled_showFloat(0,32,pid_angle.Kd,2,2,16,1);
			oled_showFloat(7*8,32,pid_angle.target,3,1,16,1);
			
			oled_showFloat(0,48,pid_angle.integral,3,1,16,1);
			oled_showFloat(7*8,48,pid_angle.output,3,1,16,1);

			oled_refresh();
			task_flags.update_oled=false;
			HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_10);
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

  /** Enables the Clock Security System
  */
  HAL_RCC_EnableCSS();
}

/* USER CODE BEGIN 4 */
// main.c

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
