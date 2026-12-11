#ifndef DOSE_TODAY_H
#define DOSE_TODAY_H

#include "dose_config.h"

/* Which pills were taken today. Only the current day is kept; a new date starts from scratch.
   Hardware-free: the caller saves it (dose_storage) after every change. */

typedef enum
{
  DOSE_PENDING = 0,    /* dose window not over yet */
  DOSE_TAKEN,          /* correct box opened inside its window */
  DOSE_MISSED,         /* window ended without opening the box */
  DOSE_NOT_TRACKED     /* box not used, or set up after its window had already ended */
} dose_status_t;

typedef struct
{
  uint8_t year;                     /* 0-99 -> 2000-2099, from the DS3231 */
  uint8_t month;                    /* 1-12 */
  uint8_t date;                     /* 1-31 */
  uint8_t status[DOSE_BOX_COUNT];   /* dose_status_t per box */
  uint8_t summary_sent;             /* 1 = ESP32 acknowledged today's summary */
} dose_today_t;

/* Starts a new day: enabled boxes -> PENDING, unused boxes -> NOT_TRACKED. */
void dose_today_new_day(dose_today_t *today, const dose_config_t *cfg,
                        uint8_t year, uint8_t month, uint8_t date);

/* 1 if the record belongs to this date. */
uint8_t dose_today_is_date(const dose_today_t *today, uint8_t year, uint8_t month, uint8_t date);

/* Bit i set = box i+1 is still PENDING. */
uint8_t dose_today_pending_mask(const dose_today_t *today);

/* PENDING -> TAKEN. Returns 1 if the status changed. */
uint8_t dose_today_mark_taken(dose_today_t *today, uint8_t box);

/* Every PENDING box whose window has closed at now_min becomes MISSED. Returns 1 if any changed. */
uint8_t dose_today_expire_missed(dose_today_t *today, const dose_config_t *cfg, uint16_t now_min);

/* After the setup was changed: unchanged boxes keep their status; changed boxes become PENDING,
   or NOT_TRACKED if they are now unused or their window is already over. Returns 1 if any changed. */
uint8_t dose_today_apply_config_change(dose_today_t *today, const dose_config_t *old_cfg,
                                       const dose_config_t *new_cfg, uint16_t now_min);

/* 1 when no box is PENDING and at least one box is TAKEN or MISSED (the day's summary is ready). */
uint8_t dose_today_all_resolved(const dose_today_t *today);

/* Status letter used in the ESP32 summary: 'T' taken, 'M' missed, 'P' pending, '-' not tracked. */
char dose_today_status_char(const dose_today_t *today, uint8_t box);

#endif
