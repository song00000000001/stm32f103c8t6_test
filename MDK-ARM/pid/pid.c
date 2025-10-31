#include "pid.h"
#include "encoder.h"
#include "ble.h"
#include "motor.h"
#define pid_deadzone 7
//#include "string.h"

volatile bool ANGLE_PID = false;

pid_pos pid_angle =   {.Kp = 0.01, .Ki = 0.00, .Kd = 0.0,
                        .integral_max=100,.output_max = 100,.target=30};

void pid_init()
{
	//HAL_TIM_Base_Start_IT(PID_TIM);
	ANGLE_PID=true;
}

float pid_cal_pos(pid_pos *pid)
{
    float error = pid->target - pid->now; 
	
		if((pid->now>0&&pid->now<3)||(pid->now<0&&pid->now>-3))
			pid->integral += error;
	
    if (pid->integral > pid->integral_max) pid->integral = 0;  
    else if(pid->integral < -pid->integral_max) pid->integral = 0;

    float derivative =  pid->now - pid->last_now;
		pid->last_now=pid->now;

    pid->output = pid->Kp * error + pid->Ki * pid->integral + pid->Kd * derivative;

    if (pid->output > pid->output_max) pid->output = pid->output_max;
    if (pid->output < -pid->output_max) pid->output = -pid->output_max;
	
		uint8_t dead_zone=pid_deadzone;
	
		if (pid->output > -dead_zone&&pid->output <0) pid->output -= dead_zone;
    if (pid->output > 0&&pid->output <dead_zone) pid->output += dead_zone;
		
    return pid->output;
}

void pid_task()
{
		

}

