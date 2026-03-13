#ifndef breathing_led_h
#define breathing_led_h
#include "main.h"
#include "tim.h"

void led_init();
#define ledon() HAL_GPIO_WritePin(led_board_GPIO_Port, led_board_Pin, GPIO_PIN_RESET)
#define ledoff() HAL_GPIO_WritePin(led_board_GPIO_Port, led_board_Pin, GPIO_PIN_SET)
#define ledtoggle() HAL_GPIO_TogglePin(led_board_GPIO_Port, led_board_Pin)

#endif
