#ifndef DOSE_CONFIG_H
#define DOSE_CONFIG_H

#include <stdint.h>

/* Pill box schedule: 7 boxes, each holds one pill taken once a day at a fixed time.
   Hardware-free, so it can also be compiled and tested on a PC. */

#define DOSE_BOX_COUNT          7u
#define DOSE_REMINDER_MIN       5u     /* reminder beeps and the dose window open 5 min before */
#define DOSE_WINDOW_AFTER_MIN   30u    /* the dose still counts as taken up to 30 min after */
#define DOSE_MINUTES_PER_DAY    1440u
#define DOSE_NO_BOX             (-1)
#define DOSE_ALL_BOXES_MASK     ((uint8_t)((1u << DOSE_BOX_COUNT) - 1u))

typedef struct
{
  uint8_t enabled;   /* 0 = box not used */
  uint8_t hour;      /* 0-23 */
  uint8_t minute;    /* 0-59 */
} dose_box_t;

typedef struct
{
  dose_box_t box[DOSE_BOX_COUNT];   /* index 0 = Box 1 */
} dose_config_t;

/* Converts a time of day to minutes after midnight (0-1439). */
uint16_t dose_time_to_minutes(uint8_t hour, uint8_t minute);

/* Minutes after midnight of the box's daily dose time. */
uint16_t dose_box_minutes(const dose_config_t *cfg, uint8_t box);

/* Disables all 7 boxes. */
void dose_config_clear(dose_config_t *cfg);

/* Number of boxes that have a dose time. */
uint8_t dose_config_count_enabled(const dose_config_t *cfg);

/* Returns the enabled box (other than skip_box) that already uses this time, or DOSE_NO_BOX. */
int8_t dose_config_find_box_at(const dose_config_t *cfg, uint8_t hour, uint8_t minute, int8_t skip_box);

/* 1 if the two configs differ for this box (enabled flag or time). */
uint8_t dose_config_box_changed(const dose_config_t *a, const dose_config_t *b, uint8_t box);

#endif
