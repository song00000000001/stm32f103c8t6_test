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
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ble.h"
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
static int16_t g_led_brightness=0;
typedef struct {
    /* rocker channel information */
 int16_t ch1;
 int16_t ch2;
 int16_t ch3;
 int16_t ch4;
 /* left and right lever information */
 uint8_t sw1;
 uint8_t sw2;
 /* mouse movement and button information */
 struct
 {
   int16_t x;
   int16_t y;
   int16_t z;

   uint8_t l;
   uint8_t r;
 } mouse;
 /* keyboard key information */
 union {
   uint16_t key_code;
   struct
   {
     uint16_t W : 1;
     uint16_t S : 1;
     uint16_t A : 1;
     uint16_t D : 1;
     uint16_t SHIFT : 1;
     uint16_t CTRL : 1;
     uint16_t Q : 1;
     uint16_t E : 1;
     uint16_t R : 1;
     uint16_t F : 1;
     uint16_t G : 1;
     uint16_t Z : 1;
     uint16_t X : 1;
     uint16_t C : 1;
     uint16_t V : 1;
     uint16_t B : 1;
   } bit;
 } kb;
 int16_t wheel;
 bool frame_lost;
 bool failsafe;
} SbusData_t;
SbusData_t my_sbus_data;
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
  MX_I2C1_Init();
  MX_TIM4_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */
  HAL_TIM_Base_Start_IT(&htim3);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

	//2.串口
	ble_Init();	

    static int16_t brightness=0,step=0;
	
    while (1)
    {
        
        // 2. 更新亮度
        brightness += step;
        if (brightness >= 100) step = -5;
        if (brightness <= 0)   step = 5;
            
        // 3. 更新全局亮度变量 (供PWM中断使用)
        g_led_brightness = brightness;
        HAL_GPIO_WritePin(GPIOB,GPIO_PIN_6,GPIO_PIN_SET);	
		/*	
		switch (1)
        {
        case 1:
            vofa_send(1, (float) brightness);
            break;
        case 2:
            vofa_send(2, (float) brightness,(float) brightness);
            break;
        case 3:
            vofa_send(3, (float) brightness,(float) brightness,(float) brightness);
            break;
        case 4:
            vofa_send(4, (float) brightness,(float) brightness,(float) brightness,(float) brightness);
            break;
		case 5:
            vofa_send(5, (float) brightness,(float) brightness,(float) brightness,(float) brightness,(float) brightness);
            break;
		case 6:
            vofa_send(6, (float) brightness,(float) brightness,(float) brightness,(float) brightness,(float) brightness,(float) brightness);
            break;
		case 7:
            vofa_send(7, (float) brightness,(float) brightness,(float) brightness,(float) brightness,(float) brightness,(float) brightness,(float) brightness);
            break;
		case 8:
            vofa_send(8, (float) brightness,(float) brightness,(float) brightness,(float) brightness,(float) brightness,(float) brightness,(float) brightness,(float) brightness);
            break;
        default:
            break;
        }*/
        my_printf("ch1:%4dch2:%4dch3:%4dch4:%4dsw1:%dsw2:%d,l:%d,f:%d\n\0",
            my_sbus_data.ch1, my_sbus_data.ch2,
            my_sbus_data.ch3,my_sbus_data.ch4,
            my_sbus_data.sw1,my_sbus_data.sw2,
            my_sbus_data.frame_lost,my_sbus_data.failsafe);

        HAL_GPIO_WritePin(GPIOB,GPIO_PIN_6,GPIO_PIN_RESET);			
		//HAL_GPIO_WritePin(GPIOB,GPIO_PIN_6,GPIO_PIN_RESET);			
		// 4. 根据当前周期延时
	    //osDelay(breath_period_ms);
		//100/5=20,20*50=1000
       HAL_Delay(1);
	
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
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  /*if (htim->Instance == TIM6)
  {
    HAL_IncTick();
  }*/
  /* USER CODE BEGIN Callback 1 */
 if (htim->Instance == TIM3) 
	{
		//led_pwm软件,tim_f=1mhz/10=100khz,pwm_f=100khz/100=1khz
		static uint8_t pwm_counter = 0;
		if (pwm_counter < g_led_brightness) {
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_RESET); 
		}
		else {
				HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_SET);
		}
		pwm_counter++;
		if (pwm_counter >= 100) {
				pwm_counter = 0;
		}
	}
  /* USER CODE END Callback 1 */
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
