#ifndef RUN_MODE_H
#define RUN_MODE_H

#include "main.h"
#include "dose_config.h"

/* Normal operation after the setup:
   - shows the clock, the next pill and today's taken / missed boxes
   - 5 min before a dose: 3 beeps of 1 s
   - correct box opened inside its window: green LED, dose marked TAKEN
   - any other box opened: red LED and buzzer while it stays open
   - window over without opening: dose marked MISSED
   - after the last dose of the day: summary sent to the ESP32
   Today's record lives in the EEPROM, so a reset keeps it. */

/* Starts run mode with this setup (kept by pointer, must stay valid). */
void run_mode_start(const dose_config_t *cfg);

/* Back from the setup: updates today's record for the boxes that changed, then redraws. */
void run_mode_resume_after_setup(const dose_config_t *old_cfg);

/* Call from the main loop while in run mode. */
void run_mode_run(void);

#endif
