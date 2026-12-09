#ifndef WS2812_H
#define WS2812_H

#include "main.h"

/* WS2812B strip on D9 / PA15, TIM2 channel 1 PWM + DMA.
   Datasheet: https://cdn-shop.adafruit.com/datasheets/WS2812B.pdf
   Bit time 1.25 us (800 kHz). 0 = high 0.4 us, 1 = high 0.8 us, then low for the rest.
   TIM2 runs at 120 MHz with period 149 (set in MX_TIM2_Init), so one tick is 8.3 ns
   and a full PWM period is 1.25 us. Duty 48 = 0.4 us, duty 96 = 0.8 us.
   A longer strip: raise WS2812_LED_COUNT. Bits past the last real pixel are ignored. */
#define WS2812_LED_COUNT  24u

extern TIM_HandleTypeDef htim2;

void ws2812_init(void);
void ws2812_poll(void);          /* moving rainbow; call from the main loop */
void ws2812_printInfo(void);

#endif
