#ifndef __TIM_SELF_H__
#define __TIM_SELF_H__

#include "main.h"
#include "tim.h"
#include <stdbool.h>

typedef struct task_flag_str{
	bool	run_pid_inc_loop;
	bool run_pid_pos_loop;
	bool update_oled;
	bool change_target;
}task_flag_str;

extern task_flag_str task_flags;
extern volatile uint16_t target_counter;
void tim3_init();
#endif
