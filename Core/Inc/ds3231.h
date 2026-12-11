#ifndef DS3231_H
#define DS3231_H

#include "main.h"

/* DS3231 datasheet: https://www.analog.com/media/en/technical-documentation/data-sheets/DS3231.pdf */

typedef struct
{
  uint8_t sec;     /* 0-59 */
  uint8_t min;     /* 0-59 */
  uint8_t hour;    /* 0-23 */
  uint8_t dow;     /* 1-7, user defined (1 = Monday) */
  uint8_t date;    /* 1-31 */
  uint8_t month;   /* 1-12 */
  uint8_t year;    /* 0-99 -> 2000-2099 */
} ds3231_time_t;

/* If the oscillator-stop flag is set, the time is loaded from the firmware build time. */
void              ds3231_init(void);
HAL_StatusTypeDef ds3231_get_time(ds3231_time_t *t);
HAL_StatusTypeDef ds3231_set_time(const ds3231_time_t *t);
/* Temperature in quarter degrees Celsius (e.g. 93 = 23.25 C). */
HAL_StatusTypeDef ds3231_get_temp_q(int16_t *temp_q);
void              ds3231_printInfo(void);

#endif
