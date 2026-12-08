#ifndef BUTTON_H
#define BUTTON_H

#include "main.h"

/* "Pill Taken" push button on D6 / PB1 (BTN_TAKEN_Pin), to GND, internal pull-up -> active LOW.
   Switch datasheet: https://www.ckswitches.com/media/1670/mp.pdf */

void button_init(void);
void button_poll(void);        /* call as often as possible from the main loop */
void button_printInfo(void);

#endif
