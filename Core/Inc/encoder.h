#ifndef ENCODER_H
#define ENCODER_H

#include "main.h"

/* KY-040 rotary encoder module (EC11-type encoder with 10 kOhm pull-ups on the module).
   Encoder datasheet: https://www.alpsalpine.com/e/products/category/encoder/sub/01/series/EC11/pmsearch.html
   If the direction is reversed, swap the CLK and DT pins below. */
#define ENC_A_PORT    GPIOA
#define ENC_A_PIN     GPIO_PIN_5   /* D13 / PA5 = CLK (also drives on-board LED1) */
#define ENC_B_PORT    GPIOA
#define ENC_B_PIN     GPIO_PIN_6   /* D12 / PA6 = DT */
#define ENC_SW_PORT   GPIOA
#define ENC_SW_PIN   GPIO_PIN_7   /* D11 / PA7 = SW, active LOW */

/* Releases SPI1 (CubeMX puts it on PA5/PA6/PA7) and sets the pins as inputs with pull-up. */
void encoder_init(void);
void encoder_poll(void);       /* call as often as possible from the main loop */
void encoder_printInfo(void);

/* Detents turned since the last call (+ = clockwise, - = counter-clockwise). */
int32_t encoder_take_delta(void);
/* 1 once per push of the encoder knob (SW), then 0 until the next push. */
uint8_t encoder_take_press(void);

#endif
