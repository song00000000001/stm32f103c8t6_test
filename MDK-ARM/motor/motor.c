#include "Motor.h"

Motor M_0   = {.Tim = M1_TIM, .EN_channel= M1_EN_CHAN,
				 .IN1_port = M1_IN1_PORT, .IN1_pin = M1_IN1_PIN,
				 .IN2_port = M1_IN2_PORT, .IN2_pin = M1_IN2_PIN };

void Motor_init()
{
	HAL_TIM_PWM_Start(M1_TIM,M1_EN_CHAN);
}


void Motor_run(float speed)
{
	Motor*motor=&M_0;
	
	if(speed>100)
		speed=100;
	else if(speed<-100)
		speed=-100;
	
	if(speed > 0)
	{
		HAL_GPIO_WritePin(motor->IN1_port, motor->IN1_pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(motor->IN2_port, motor->IN2_pin, GPIO_PIN_RESET);
	}
	else if(speed < 0)
	{
		speed = -speed;
		HAL_GPIO_WritePin(motor->IN1_port, motor->IN1_pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(motor->IN2_port, motor->IN2_pin, GPIO_PIN_SET);
	}
	else 
	{
		HAL_GPIO_WritePin(motor->IN1_port, motor->IN1_pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(motor->IN2_port, motor->IN2_pin, GPIO_PIN_RESET);
	}
	
	int16_t actual_speed = (int16_t)(speed * MOTOR_ARR * 0.01);
	__HAL_TIM_SetCompare(motor->Tim, motor->EN_channel, actual_speed); 

}


