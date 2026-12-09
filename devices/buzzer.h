#ifndef BUZZER_H
#define BUZZER_H

#include "main.h"

/* Active buzzer module with 3 pins: VCC -> 3V3, I/O -> D3 / PB0, GND -> GND.
   The module switches the buzzer with a transistor and is low-level trigger:
   I/O LOW = sound, I/O HIGH = quiet. See docs/wiring_diagram.svg. */
#define BUZZER_SOUND_LEVEL  GPIO_PIN_RESET
#define BUZZER_QUIET_LEVEL  GPIO_PIN_SET

void buzzer_init(void);
void buzzer_set(uint8_t on);
void buzzer_poll(void);        /* quiet 10 s, then a 0.5 s beep; call from the main loop */
void buzzer_printInfo(void);

#endif
