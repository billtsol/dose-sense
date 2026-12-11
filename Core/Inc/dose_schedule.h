#ifndef DOSE_SCHEDULE_H
#define DOSE_SCHEDULE_H

#include "dose_config.h"

/* Dose windows of one day. Times are minutes after midnight (0-1439).
   A box's window runs from (dose time - DOSE_REMINDER_MIN) to (dose time + DOSE_WINDOW_AFTER_MIN),
   but ends earlier when the window of the next dose of the day starts. Hardware-free. */

typedef enum
{
  DOSE_WINDOW_UPCOMING = 0,   /* before the window */
  DOSE_WINDOW_REMINDER,       /* last 5 minutes before the dose time */
  DOSE_WINDOW_OPEN,           /* from the dose time to the end of the window */
  DOSE_WINDOW_CLOSED          /* window is over for today */
} dose_window_t;

/* First minute of the box's window (reminder start). */
uint16_t dose_schedule_window_start(const dose_config_t *cfg, uint8_t box);

/* First minute after the box's window (exclusive end). Always later than the dose time. */
uint16_t dose_schedule_window_end(const dose_config_t *cfg, uint8_t box);

/* Where now_min is relative to the box's window. */
dose_window_t dose_schedule_window_state(const dose_config_t *cfg, uint8_t box, uint16_t now_min);

/* The box whose pill may be taken right now: enabled, bit set in pending_mask, and now_min inside
   its window (REMINDER or OPEN). Earliest dose time wins. Returns DOSE_NO_BOX if none. */
int8_t dose_schedule_find_active_box(const dose_config_t *cfg, uint8_t pending_mask, uint16_t now_min);

/* The next pill to show on the screen: earliest-time box in pending_mask whose window is not
   closed yet. Returns DOSE_NO_BOX if nothing is left today. */
int8_t dose_schedule_find_next_box(const dose_config_t *cfg, uint8_t pending_mask, uint16_t now_min);

/* Earliest enabled box of the day (shown as "tomorrow" when today is done), or DOSE_NO_BOX. */
int8_t dose_schedule_first_box_of_day(const dose_config_t *cfg);

#endif
