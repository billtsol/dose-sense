#ifndef BUZZER_H
#define BUZZER_H

#include "main.h"

/* Active buzzer on D3 / PB0. It has its own oscillator: HIGH = sound, LOW = quiet.
   Wiring: buzzer + to D3, buzzer - to GND. See docs/wiring_diagram.svg. */

void buzzer_init(void);
void buzzer_poll(void);        /* quiet 10 s, then a 0.5 s beep; call from the main loop */
void buzzer_printInfo(void);

#endif
