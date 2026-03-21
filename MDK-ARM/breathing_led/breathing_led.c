#include "breathing_led.h"

void led_init(){
	uint16_t freq = 1000;									//频率
  uint16_t count_period = 1000000/freq;					//周期
  float delta_pwm = 0.5;								//占空比
  uint16_t ccr = delta_pwm*count_period;				//定时器溢出寄存器的比较值
  //__HAL_TIM_SetAutoreload(&htim1,count_period);			//配置定时器周期 
  //__HAL_TIM_SetCompare(&htim1,TIM_CHANNEL_1, 500);    	//修改比较值，修改占空比
  //HAL_TIM_PWM_Start(&htim1,TIM_CHANNEL_1);				//PA8
}