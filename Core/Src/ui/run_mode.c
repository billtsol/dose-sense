#include "run_mode.h"
#include "dose_alerts.h"
#include "dose_schedule.h"
#include "dose_storage.h"
#include "dose_today.h"
#include "ds3231.h"
#include "esp_link.h"
#include "lid_monitor.h"
#include "ui_screens.h"
#include <stdio.h>
#include <string.h>

#define CLOCK_READ_MS  250u

/* What is on the screen now, so only changed parts are redrawn. */
typedef struct
{
  uint8_t        hour, minute;
  uint8_t        date, month, year;
  ui_next_kind_t next_kind;
  int8_t         next_box;
  uint8_t        status[DOSE_BOX_COUNT];
  uint8_t        wifi_up;
} screen_t;

static const dose_config_t *config;
static dose_today_t today;
static uint8_t      today_ready;        /* today's record loaded / started for the current date */
static uint8_t      summary_pending;    /* today's summary queued, waiting for the ESP32 ACK */
static uint8_t      reminded_mask;      /* boxes that already beeped today */
static uint8_t      correct_open_mask;  /* boxes opened correctly that are still open */

static ds3231_time_t clock_now;
static uint8_t       clock_valid;
static uint32_t      clock_read_ms;

static screen_t shown;
static uint8_t  screen_dirty;           /* 1 = redraw everything */
static uint8_t  frame_drawn_without_clock;

/* Reads the DS3231 every 250 ms. On an I2C error the last good time is kept. */
static void read_clock(void)
{
  ds3231_time_t t;

  if (clock_valid && HAL_GetTick() - clock_read_ms < CLOCK_READ_MS)
  {
    return;
  }
  clock_read_ms = HAL_GetTick();
  if (ds3231_get_time(&t) == HAL_OK && t.month >= 1u && t.month <= 12u && t.date >= 1u)
  {
    clock_now = t;
    clock_valid = 1;
  }
}

static uint16_t now_minutes(void)
{
  return dose_time_to_minutes(clock_now.hour, clock_now.min);
}

/* Saves today's record to the EEPROM. */
static void save_today(void)
{
  dose_storage_save_today(&today);
}

/* Ends a day that is no longer today: every still-pending dose counts as missed, and the summary
   goes to the ESP32 if it was never acknowledged. */
static void finish_old_day(void)
{
  dose_today_expire_missed(&today, config, DOSE_MINUTES_PER_DAY);
  if (!today.summary_sent && dose_today_all_resolved(&today))
  {
    esp_link_send_day_summary(&today, config);
  }
}

/* Loads today's record after start-up and starts a fresh one when the date changes. */
static void handle_day_change(void)
{
  uint8_t record_valid = 1;

  if (!today_ready)
  {
    record_valid = dose_storage_load_today(&today);
    today_ready = 1;
  }
  if (record_valid && dose_today_is_date(&today, clock_now.year, clock_now.month, clock_now.date))
  {
    return;
  }
  if (record_valid)
  {
    finish_old_day();
  }
  dose_today_new_day(&today, config, clock_now.year, clock_now.month, clock_now.date);
  summary_pending = 0;
  reminded_mask = 0;
  save_today();
  printf("[RUN] new day %02u/%02u/20%02u\r\n", (unsigned)today.date, (unsigned)today.month,
         (unsigned)today.year);
}

/* Starts the 3-beep reminder once per dose, when its 5-minute reminder window begins. */
static void handle_reminders(uint16_t now_min)
{
  uint8_t pending = dose_today_pending_mask(&today);

  for (uint8_t i = 0; i < DOSE_BOX_COUNT; i++)
  {
    uint8_t bit = (uint8_t)(1u << i);
    if (config->box[i].enabled && (pending & bit) && !(reminded_mask & bit) &&
        dose_schedule_window_state(config, i, now_min) == DOSE_WINDOW_REMINDER)
    {
      reminded_mask |= bit;
      alerts_start_reminder();
      printf("[RUN] reminder box %u\r\n", (unsigned)(i + 1u));
    }
  }
}

/* Lid openings: the box of the open dose window counts as taken (green LED); any other open box
   sounds the buzzer and lights the red LED until it is closed. */
static void handle_lids(uint16_t now_min)
{
  uint8_t opened = lid_monitor_take_opened();
  uint8_t open = lid_monitor_open_mask();
  int8_t active = dose_schedule_find_active_box(config, dose_today_pending_mask(&today), now_min);

  for (uint8_t i = 0; i < DOSE_BOX_COUNT; i++)
  {
    uint8_t bit = (uint8_t)(1u << i);
    if (!(opened & bit))
    {
      continue;
    }
    if ((int8_t)i == active && dose_today_mark_taken(&today, i))
    {
      correct_open_mask |= bit;
      save_today();
      printf("[RUN] box %u TAKEN\r\n", (unsigned)(i + 1u));
    }
    else
    {
      printf("[RUN] box %u opened at the wrong time\r\n", (unsigned)(i + 1u));
    }
  }

  correct_open_mask &= open;
  alerts_set_wrong_box((open & (uint8_t)~correct_open_mask) != 0u);
  alerts_set_correct_box(correct_open_mask != 0u);
}

/* Sends the day's summary after the last dose, and records the ESP32's ACK. */
static void handle_summary(void)
{
  if (esp_link_take_summary_acked() && summary_pending)
  {
    summary_pending = 0;
    today.summary_sent = 1;
    save_today();
  }
  if (!today.summary_sent && !summary_pending && dose_today_all_resolved(&today))
  {
    esp_link_send_day_summary(&today, config);
    summary_pending = 1;
  }
}

/* Works out what the "next pill" block should show. */
static void compute_next(ui_next_kind_t *kind, int8_t *box, uint16_t now_min)
{
  *box = dose_schedule_find_next_box(config, dose_today_pending_mask(&today), now_min);
  if (*box != DOSE_NO_BOX)
  {
    dose_window_t w = dose_schedule_window_state(config, (uint8_t)*box, now_min);
    *kind = (w == DOSE_WINDOW_REMINDER || w == DOSE_WINDOW_OPEN) ? UI_TAKE_NOW : UI_NEXT_PILL;
    return;
  }
  if (dose_config_count_enabled(config) == 0u)
  {
    *kind = UI_NO_DOSES;
    return;
  }
  *kind = UI_DONE_TODAY;
  *box = dose_schedule_first_box_of_day(config);
}

/* Redraws the parts of the screen whose content changed. */
static void update_screen(uint16_t now_min)
{
  screen_t s;

  memset(&s, 0, sizeof(s));
  s.hour = clock_now.hour;
  s.minute = clock_now.min;
  s.date = clock_now.date;
  s.month = clock_now.month;
  s.year = clock_now.year;
  compute_next(&s.next_kind, &s.next_box, now_min);
  memcpy(s.status, today.status, sizeof(s.status));
  s.wifi_up = esp_link_wifi_up();

  if (screen_dirty)
  {
    ui_run_draw_frame();
  }
  if (screen_dirty || s.hour != shown.hour || s.minute != shown.minute)
  {
    ui_run_draw_clock(s.hour, s.minute);
  }
  if (screen_dirty || s.date != shown.date || s.month != shown.month || s.year != shown.year)
  {
    ui_run_draw_date(s.date, s.month, s.year);
  }
  if (screen_dirty || s.next_kind != shown.next_kind || s.next_box != shown.next_box)
  {
    uint8_t h = (s.next_box != DOSE_NO_BOX) ? config->box[s.next_box].hour : 0u;
    uint8_t m = (s.next_box != DOSE_NO_BOX) ? config->box[s.next_box].minute : 0u;
    ui_run_draw_next(s.next_kind, s.next_box, h, m);
  }
  if (screen_dirty || memcmp(s.status, shown.status, sizeof(s.status)) != 0)
  {
    ui_run_draw_today(&today);
  }
  if (screen_dirty || s.wifi_up != shown.wifi_up)
  {
    ui_draw_wifi_status(s.wifi_up);
  }
  shown = s;
  screen_dirty = 0;
}

void run_mode_start(const dose_config_t *cfg)
{
  config = cfg;
  today_ready = 0;
  summary_pending = 0;
  reminded_mask = 0;
  correct_open_mask = 0;
  clock_valid = 0;
  screen_dirty = 1;
  frame_drawn_without_clock = 0;
  (void)lid_monitor_take_opened();
}

void run_mode_resume_after_setup(const dose_config_t *old_cfg)
{
  read_clock();
  if (today_ready && clock_valid)
  {
    for (uint8_t i = 0; i < DOSE_BOX_COUNT; i++)
    {
      if (dose_config_box_changed(old_cfg, config, i))
      {
        reminded_mask &= (uint8_t)~(1u << i);
      }
    }
    if (dose_today_apply_config_change(&today, old_cfg, config, now_minutes()))
    {
      summary_pending = 0;
      save_today();
    }
  }
  correct_open_mask = 0;
  screen_dirty = 1;
  frame_drawn_without_clock = 0;
  (void)lid_monitor_take_opened();
}

void run_mode_run(void)
{
  read_clock();
  if (!clock_valid)
  {
    if (screen_dirty && !frame_drawn_without_clock)
    {
      ui_run_draw_frame();
      frame_drawn_without_clock = 1;
    }
    return;
  }
  frame_drawn_without_clock = 0;
  uint16_t now_min = now_minutes();

  handle_day_change();
  if (dose_today_expire_missed(&today, config, now_min))
  {
    save_today();
  }
  handle_reminders(now_min);
  handle_lids(now_min);
  handle_summary();
  update_screen(now_min);
}
