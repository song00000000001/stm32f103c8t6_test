#include "tim_self.h"

task_flag_str task_flags={
	.request_encorder_read=false,
	.run_pid_loop=false,
	.update_oled=false,
	.refresh_oled=false,
	.	change_target=false
};

volatile uint8_t pid_counter,oled_counter;
volatile uint16_t target_counter;

void tim3_init(){
	pid_counter=0;
	oled_counter=0;
	target_counter=0;
	HAL_TIM_Base_Start_IT(&htim3);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) // 该函数在 stm32f1xx_hal_tim.c 中定义为弱函数(__weak)，由用户再定义
{
	//1kHz Timer ISR
	if(htim == &htim3)
	{

		// 任务1: 每1ms触发一次编码器读取 (1kHz)
		//task_flags.request_encorder_read = true;
		
		// 任务2: 每1ms运行一次PID计算 (500Hz)
	//	pid_counter++;
	//	if (pid_counter >= 2) {
			task_flags.run_pid_loop = true;
	//		pid_counter = 0;
	//	}

		// 任务3: 每200ms更新一次OLED显存 (5Hz),任务3和4分时错开运行,防止集中。
		oled_counter++;
		if (oled_counter == 100) {
			task_flags.update_oled = true;
		}
		
		// 任务4: 每200ms更新一次OLED显示 (5Hz)
		if (oled_counter >= 200) {
			task_flags.refresh_oled = true;
			oled_counter = 0;
		}
		//以上语句执行时间3.9us
		
		// 任务5: 每2s改变一次target
		target_counter++;
		if(target_counter >= 2000){
			task_flags.change_target= true;
			target_counter=0;
		}
		

	}

}

/*
	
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

*/

