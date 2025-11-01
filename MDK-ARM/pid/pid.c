#include "pid.h"
#include "encoder.h"
#include "ble.h"
#include "motor.h"
#include <math.h>

#define pid_deadzone 7
//#include "string.h"

volatile bool ANGLE_PID = false;

pid_pos pid_angle =   {.Kp = 0.56, .Ki = 0.00, .Kd = 20.0,
                        .integral_max=1000,.output_max = 100,.target=30};

void pid_init()
{
	//HAL_TIM_Base_Start_IT(PID_TIM);
	ANGLE_PID=true;
}



float pid_cal_pos(pid_pos *pid)
{
    float error = pid->target - pid->now; 
#if 0	
		pid->integral += error;
#else
		//积分分离
		if(fabs(error) < 5.0) // 当误差小于5度时，才启动积分来消除静差
		{
				pid->integral += error;
		}
#endif

    //积分限幅
		if (pid->integral > pid->integral_max) {
				pid->integral = pid->integral_max;
		} else if (pid->integral < -pid->integral_max) {
				pid->integral = -pid->integral_max;
		} 

    float derivative =  -(pid->now - pid->last_now);
		pid->last_now=pid->now;
		
		/*尝试在误差低时给低kp抑制超调
		if(fabs(error)<5)
			pid->output = pid->Kp * error*0.1 + pid->Ki * pid->integral + pid->Kd * derivative;
		else
		*/
		//计算输出
		pid->output = pid->Kp * error + pid->Ki * pid->integral + pid->Kd * derivative;

		//输出限幅
    if (pid->output > pid->output_max) pid->output = pid->output_max;
    if (pid->output < -pid->output_max) pid->output = -pid->output_max;
	
		//死区补偿
		float dead_zone=5.4;
		if (pid->output > -dead_zone&&pid->output <0 &&fabs(error)>=0.2) 
			pid->output -=dead_zone;
    if (pid->output > 0&&pid->output <dead_zone &&fabs(error)>=0.2) 
			pid->output += dead_zone;
		
    return pid->output;
}

void pid_task()
{
		

}

