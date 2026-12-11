#include "setup_menu.h"
#include "dose_storage.h"
#include "encoder.h"
#include "ui_screens.h"
#include <stdio.h>

#define HOUR_OFF          (-1)
#define DEFAULT_HOUR      8
#define DEFAULT_MINUTE    0u

typedef enum
{
  SETUP_LIST = 0,
  SETUP_EDIT_HOUR,
  SETUP_EDIT_MINUTE
} setup_state_t;

static dose_config_t *config;
static setup_state_t  state;
static uint8_t        cursor;        /* 0..6 = Box 1..7, 7 = DONE */
static int8_t         edit_hour;     /* HOUR_OFF or 0..23 */
static uint8_t        edit_minute;   /* 0..59 */
static uint8_t        message_shown;

/* Adds delta to value and wraps it into [min, max]. */
static int16_t wrap_add(int16_t value, int32_t delta, int16_t min, int16_t max)
{
  int32_t span = (int32_t)max - min + 1;
  int32_t v = ((int32_t)value - min + delta) % span;

  if (v < 0)
  {
    v += span;
  }
  return (int16_t)(v + min);
}

/* Shows the box list with the cursor on the current row. */
static void enter_list(void)
{
  state = SETUP_LIST;
  ui_setup_list_draw_all(config, cursor);
}

/* Opens the time screen of the box under the cursor, starting from its saved time. */
static void enter_edit(void)
{
  const dose_box_t *b = &config->box[cursor];

  edit_hour = b->enabled ? (int8_t)b->hour : DEFAULT_HOUR;
  edit_minute = b->enabled ? b->minute : DEFAULT_MINUTE;
  state = SETUP_EDIT_HOUR;
  message_shown = 0;
  ui_setup_edit_draw_all(cursor);
  ui_setup_edit_draw_time(edit_hour, edit_minute, 0);
}

/* Writes the box (enabled with the edited time, or deleted) to the config and the EEPROM. */
static void save_box(uint8_t enabled)
{
  dose_box_t *b = &config->box[cursor];

  b->enabled = enabled;
  b->hour = enabled ? (uint8_t)edit_hour : 0u;
  b->minute = enabled ? edit_minute : 0u;
  dose_storage_save_config(config);
  printf("[SETUP] box %u %s %02u:%02u\r\n", (unsigned)(cursor + 1u),
         enabled ? "set" : "deleted", (unsigned)b->hour, (unsigned)b->minute);
}

/* List screen: move the cursor, open a box, or finish on DONE. */
static uint8_t run_list(int32_t delta, uint8_t pressed)
{
  if (delta != 0)
  {
    uint8_t old = cursor;
    cursor = (uint8_t)wrap_add(cursor, delta, 0, UI_SETUP_ROW_DONE);
    ui_setup_list_draw_row(config, old, 0);
    ui_setup_list_draw_row(config, cursor, 1);
  }
  if (!pressed)
  {
    return 0;
  }
  if (cursor == UI_SETUP_ROW_DONE)
  {
    return dose_config_count_enabled(config) > 0u;
  }
  enter_edit();
  return 0;
}

/* Hour field: turning goes OFF, 0..23; push deletes the box (OFF) or moves to the minutes. */
static void run_edit_hour(int32_t delta, uint8_t pressed)
{
  if (delta != 0)
  {
    edit_hour = (int8_t)wrap_add(edit_hour, delta, HOUR_OFF, 23);
    ui_setup_edit_draw_time(edit_hour, edit_minute, 0);
  }
  if (!pressed)
  {
    return;
  }
  if (edit_hour == HOUR_OFF)
  {
    save_box(0);
    enter_list();
    return;
  }
  state = SETUP_EDIT_MINUTE;
  ui_setup_edit_draw_time(edit_hour, edit_minute, 1);
}

/* Minute field: push saves the box unless another box already uses this time. */
static void run_edit_minute(int32_t delta, uint8_t pressed)
{
  if (delta != 0)
  {
    edit_minute = (uint8_t)wrap_add(edit_minute, delta, 0, 59);
    ui_setup_edit_draw_time(edit_hour, edit_minute, 1);
    if (message_shown)
    {
      ui_setup_edit_draw_message(NULL);
      message_shown = 0;
    }
  }
  if (!pressed)
  {
    return;
  }
  if (dose_config_find_box_at(config, (uint8_t)edit_hour, edit_minute, (int8_t)cursor) != DOSE_NO_BOX)
  {
    ui_setup_edit_draw_message("Time in use");
    message_shown = 1;
    return;
  }
  save_box(1);
  enter_list();
}

void setup_menu_start(dose_config_t *cfg)
{
  config = cfg;
  cursor = 0;
  (void)encoder_take_delta();
  (void)encoder_take_press();
  enter_list();
}

uint8_t setup_menu_run(void)
{
  int32_t delta = encoder_take_delta();
  uint8_t pressed = encoder_take_press();

  switch (state)
  {
    case SETUP_EDIT_HOUR:
      run_edit_hour(delta, pressed);
      return 0;
    case SETUP_EDIT_MINUTE:
      run_edit_minute(delta, pressed);
      return 0;
    default:
      return run_list(delta, pressed);
  }
}
