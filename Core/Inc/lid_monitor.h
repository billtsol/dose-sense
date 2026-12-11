#ifndef LID_MONITOR_H
#define LID_MONITOR_H

#include "main.h"

/* Watches the 7 Hall lid sensors (MCP23017) and turns their levels into open events.
   Bit i of every mask = Box i+1. An I2C read error keeps the last known state. */

/* Reads the current state; lids that are already open at start-up do not count as openings. */
void lid_monitor_init(void);

/* Samples the sensors every 50 ms. Call from the main loop. */
void lid_monitor_poll(void);

/* Lids that are open right now. */
uint8_t lid_monitor_open_mask(void);

/* Lids that went from closed to open since the last call. */
uint8_t lid_monitor_take_opened(void);

#endif
