#ifndef DOSE_ALERTS_H
#define DOSE_ALERTS_H

#include "main.h"

/* Buzzer and LED feedback, all non-blocking. alerts_poll() decides the buzzer level:
   it sounds while a wrong box is open or during a reminder beep. */

/* Everything off. */
void alerts_init(void);

/* Reminder before a dose: 3 beeps of 1 s with 1 s of silence between them. */
void alerts_start_reminder(void);

/* Wrong box open: red LED on and buzzer sounding until called with 0. */
void alerts_set_wrong_box(uint8_t on);

/* Correct box open: green LED on until called with 0. */
void alerts_set_correct_box(uint8_t on);

/* Stops the reminder and turns both LEDs and the buzzer off (used when entering the setup). */
void alerts_all_off(void);

/* Call from the main loop. */
void alerts_poll(void);

#endif
