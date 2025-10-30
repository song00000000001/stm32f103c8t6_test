#include "pid.h"
#include "encoder.h"
#include "ble.h"
#include "motor.h"
//#include "string.h"

volatile bool ANGLE_PID = false;

pid_pos pid_angle =   {.Kp = 1, .Ki = 0, .Kd = 0,
                        .integral_max=100,.output_max = 100};

void pid_init()
{
	//HAL_TIM_Base_Start_IT(PID_TIM);
	ANGLE_PID=true;
}

float pid_cal_pos(pid_pos *pid)
{
    float error = pid->target - pid->now; 
	
    pid->integral += error;
	
    if (pid->integral > pid->integral_max) pid->integral = 0;  
    else if(pid->integral < -pid->integral_max) pid->integral = 0;

    float derivative = error - pid->last_err;
    pid->last_err = error;

    pid->output = pid->Kp * error + pid->Ki * pid->integral + pid->Kd * derivative;

    if (pid->output > pid->output_max) pid->output = pid->output_max;
    if (pid->output < -pid->output_max) pid->output = -pid->output_max;
		
    return pid->output;
}

void pid_task()
{
		pid_angle.now =  (int16_t)__HAL_TIM_GET_COUNTER(EN1_TIM);
		__HAL_TIM_SET_COUNTER(EN1_TIM, 0);	  

		if(ANGLE_PID)
		{
			Motor_run(pid_cal_pos(&pid_angle));
			vofa_send(2,(float)pid_angle.output,(float)pid_angle.now);	
		}
		else{
			Motor_run(0);
		}
		
}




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


