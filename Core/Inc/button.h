#ifndef BUTTON_H
#define BUTTON_H

#include "main.h"

/* "Setup" button (re-enters the box/time setup) = blue USER button B2 on the B-L4S5I-IOT01A board, on PC13 (BUTTON_EXTI13_Pin).
   The board has an external pull-up: pressed = LOW, released = HIGH -> active LOW, no wiring needed.
   Board user manual UM2708, chapter 6.12 "Buttons and LEDs":
   https://www.st.com/resource/en/user_manual/um2708-discovery-kit-for-iot-node-multichannel-communication-with-stm32l4-series-stmicroelectronics.pdf */

void button_init(void);
void button_poll(void);        /* call as often as possible from the main loop */
void button_printInfo(void);
/* 1 once per press, then 0 until the next press. */
uint8_t button_take_press(void);

#endif
