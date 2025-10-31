#include "pid.h"
#include "encoder.h"
#include "ble.h"
#include "motor.h"
//#include "string.h"

volatile bool ANGLE_PID = false;

pid_pos pid_angle =   {.Kp = 0.38, .Ki = 0, .Kd = 0,
                        .integral_max=100,.output_max = 100,.target=30};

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
	
		uint8_t dead_zone=4;
	
		if (pid->output > -dead_zone&&pid->output <0) pid->output = -dead_zone;
    if (pid->output > 0&&pid->output <dead_zone) pid->output = dead_zone;
		
    return pid->output;
}

void pid_task()
{
		

}

