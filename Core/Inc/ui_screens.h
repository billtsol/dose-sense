#ifndef UI_SCREENS_H
#define UI_SCREENS_H

#include "main.h"
#include "dose_config.h"
#include "dose_today.h"

/* Every screen drawn on the 128x160 ST7735. The "draw_all" functions clear the screen; the other
   functions repaint only their own area, so callers redraw just what changed. */

#define UI_SETUP_ROW_DONE  DOSE_BOX_COUNT   /* row index of "DONE" below Box 1..7 */

typedef enum
{
  UI_NEXT_PILL = 0,   /* next dose later today */
  UI_TAKE_NOW,        /* dose window is open: take it now */
  UI_DONE_TODAY,      /* nothing left today; box/time = first dose tomorrow */
  UI_NO_DOSES         /* no box set up */
} ui_next_kind_t;

/* ---- Setup: box list ---- */

/* Title and the 8 rows: Box 1..7 with their time (or --:--) and DONE. */
void ui_setup_list_draw_all(const dose_config_t *cfg, uint8_t cursor);

/* Repaints one row; selected = highlighted with the cursor. */
void ui_setup_list_draw_row(const dose_config_t *cfg, uint8_t row, uint8_t selected);

/* ---- Setup: time of one box ---- */

/* Box title and the help lines. */
void ui_setup_edit_draw_all(uint8_t box);

/* The big HH:MM; hour < 0 shows OFF (box will be deleted). The field being edited is yellow. */
void ui_setup_edit_draw_time(int8_t hour, uint8_t minute, uint8_t editing_minute);

/* Red message line under the time (e.g. "Time in use"); NULL or "" clears it. */
void ui_setup_edit_draw_message(const char *msg);

/* ---- Run mode ---- */

/* Static parts: title and the "Today" label. */
void ui_run_draw_frame(void);

/* Big current time HH:MM. */
void ui_run_draw_clock(uint8_t hour, uint8_t minute);

/* Date DD/MM/20YY under the title. */
void ui_run_draw_date(uint8_t date, uint8_t month, uint8_t year);

/* The "next pill" block: label, "Box N" and the dose time. */
void ui_run_draw_next(ui_next_kind_t kind, int8_t box, uint8_t hour, uint8_t minute);

/* Row of 7 squares: green = taken, red = missed, grey = pending, dark = not tracked. */
void ui_run_draw_today(const dose_today_t *today);

/* Small "WiFi" mark in the top-right corner: green = ESP32 online, red = offline. */
void ui_draw_wifi_status(uint8_t up);

#endif
