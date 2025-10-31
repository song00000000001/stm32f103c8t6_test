#ifndef __TIM_SELF_H__
#define __TIM_SELF_H__

#include "main.h"
#include "tim.h"
#include <stdbool.h>

typedef struct task_flag_str{
	bool request_encorder_read;
	bool run_pid_loop;
	bool update_oled;
	bool refresh_oled;
	
}task_flag_str;

extern task_flag_str task_flags;
extern volatile uint8_t pid_counter,oled_counter;


void tim3_init();
#endif
