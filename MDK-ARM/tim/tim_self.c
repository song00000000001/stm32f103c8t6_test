#include "tim_self.h"

task_flag_str task_flags={
	.request_encorder_read=false,
	.run_pid_loop=false,
	.update_oled=false
};

volatile uint8_t pid_counter,oled_counter;

void tim3_init(){
	pid_counter=0;
	oled_counter=0;
	HAL_TIM_Base_Start_IT(&htim3);
}



#if 1
/* USER CODE BEGIN 1 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) // 该函数在 stm32f1xx_hal_tim.c 中定义为弱函数(__weak)，由用户再定义
{
	// 伪代码: 1kHz Timer ISR
	if(htim == &htim3)
	{

		// 任务1: 每1ms触发一次编码器读取 (1kHz)
		//执行时间348ns
		HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_15);
		task_flags.request_encorder_read = true;
		HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_15);
		
		// 任务2: 每2ms运行一次PID计算 (500Hz)
		//执行时间348ns
		pid_counter++;
		if (pid_counter >= 2) {
			HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_14);
			task_flags.run_pid_loop = true;
			pid_counter = 0;
			HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_14);
		}

		// 任务3: 每100ms更新一次OLED (10Hz)
		//执行时间390ns
		oled_counter++;
		if (oled_counter >= 100) {
			HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_13);
			task_flags.update_oled = true;
			oled_counter = 0;
			HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_13);
		}
		
		// ... 清除中断标志位 ...
		
	}

}
/* USER CODE END 1 */
#else
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if(1)//htim == (PID_TIM))
	{

		pid_angle.now =  (int16_t)__HAL_TIM_GET_COUNTER(EN1_TIM);
		__HAL_TIM_SET_COUNTER(EN1_TIM, 0);	  

		if(ANGLE_PID)
		{
			Motor_run(pid_cal_pos(&pid_angle));
		}
		else{
			Motor_run(0);
		}
#	if 1
			vofa_send(2,(float)pid_angle.output,(float)pid_angle.now);	
#else
			// 使用sprintf直接格式化到字符串
				sprintf((char*)ble_txBuffer, "S%+06.2f%+06.2f%+06.2f%+06.2fE", 
				(float)pid_upright_t.now, 
				(float)pid_upright_t.target, 
				(float)pid_speed_t.now, 
				(float)pid_speed_t.target);

				// 发送BLE数据（假设tail是字符串长度，这里用strlen获取）
				BLE_print(ble_txBuffer, strlen((char*)ble_txBuffer));	
#endif
		
	}
}



#endif

