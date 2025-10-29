#ifndef breathing_led_h
#define breathing_led_h
#include "main.h"
#include "tim.h"

void led_init();
void led_brightness(uint16_t brightness);
extern uint16_t led_cycle;
#endif
