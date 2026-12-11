#ifndef SETUP_MENU_H
#define SETUP_MENU_H

#include "main.h"
#include "dose_config.h"

/* Box setup with the rotary encoder only.
   List screen: turn = move between Box 1..7 and DONE, push = open the box (or finish on DONE).
   Box screen:  turn = change the hour (OFF deletes the box), push; turn = change the minute, push.
   Every saved box is written to the EEPROM right away. */

/* Opens the list screen and edits cfg in place. */
void setup_menu_start(dose_config_t *cfg);

/* Call from the main loop while in setup. Returns 1 when DONE was chosen (at least one box set). */
uint8_t setup_menu_run(void);

#endif
