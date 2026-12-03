#ifndef SCHEDULE_H
#define SCHEDULE_H

#include <stdint.h>

typedef struct
{
  uint8_t hour;
  uint8_t minute;
  uint8_t day_mask;
  uint8_t enabled;
} schedule_entry_t;

typedef enum
{
  SCHED_LOAD_OK = 0,
  SCHED_LOAD_BAD_CRC,
  SCHED_LOAD_IO_ERROR
} schedule_load_t;

#endif