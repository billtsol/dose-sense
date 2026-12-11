#include "ui_screens.h"
#include "st7735.h"
#include <stdio.h>

#define UI_GREY       0x8410u
#define UI_DARK_GREY  0x2104u

/* Character cell of the 5x7 font is 6x8 pixels per scale step. */
#define CHAR_W(scale)  (6u * (scale))
#define CHAR_H(scale)  (8u * (scale))

/* Setup list layout */
#define LIST_TOP       14u
#define LIST_ROW_H     18u
#define LIST_SCALE     2u

/* Setup edit layout */
#define EDIT_TIME_Y    58u
#define EDIT_TIME_X    4u
#define EDIT_SCALE     4u
#define EDIT_MSG_Y     100u

/* Run layout */
#define RUN_DATE_Y     22u
#define RUN_CLOCK_Y    34u
#define RUN_NEXT_Y     62u
#define RUN_NEXT_H     64u
#define RUN_TODAY_Y    128u
#define RUN_BOXES_Y    140u
#define RUN_BOX_SIZE   16u
#define RUN_BOX_STEP   18u
#define WIFI_X         98u

/* Draws text centered horizontally. */
static void draw_centered(uint16_t y, const char *s, uint16_t fg, uint8_t scale)
{
  uint16_t len = 0;

  while (s[len] != '\0')
  {
    len++;
  }
  uint16_t w = (uint16_t)(len * CHAR_W(scale));
  uint16_t x = (w < ST7735_WIDTH) ? (uint16_t)((ST7735_WIDTH - w) / 2u) : 0u;
  st7735_drawString(x, y, s, fg, ST7735_BLACK, scale);
}

/* ---- Setup: box list ---- */

void ui_setup_list_draw_all(const dose_config_t *cfg, uint8_t cursor)
{
  st7735_fillScreen(ST7735_BLACK);
  st7735_drawString(2, 2, "SETUP  turn / push", ST7735_CYAN, ST7735_BLACK, 1);
  for (uint8_t row = 0; row <= UI_SETUP_ROW_DONE; row++)
  {
    ui_setup_list_draw_row(cfg, row, row == cursor);
  }
}

void ui_setup_list_draw_row(const dose_config_t *cfg, uint8_t row, uint8_t selected)
{
  char text[12];
  uint16_t color;
  char mark = selected ? '>' : ' ';

  if (row == UI_SETUP_ROW_DONE)
  {
    snprintf(text, sizeof(text), "%cDONE    ", mark);
    color = dose_config_count_enabled(cfg) ? ST7735_GREEN : UI_GREY;
  }
  else if (cfg->box[row].enabled)
  {
    snprintf(text, sizeof(text), "%cB%u %02u:%02u", mark, (unsigned)(row + 1u),
             (unsigned)cfg->box[row].hour, (unsigned)cfg->box[row].minute);
    color = ST7735_WHITE;
  }
  else
  {
    snprintf(text, sizeof(text), "%cB%u --:--", mark, (unsigned)(row + 1u));
    color = UI_GREY;
  }
  if (selected)
  {
    color = ST7735_YELLOW;
  }
  st7735_drawString(2, (uint16_t)(LIST_TOP + row * LIST_ROW_H), text, color, ST7735_BLACK, LIST_SCALE);
}

/* ---- Setup: time of one box ---- */

void ui_setup_edit_draw_all(uint8_t box)
{
  char title[8];

  st7735_fillScreen(ST7735_BLACK);
  snprintf(title, sizeof(title), "Box %u", (unsigned)(box + 1u));
  draw_centered(6, title, ST7735_CYAN, 3);
  st7735_drawString(2, 120, "Turn: change", UI_GREY, ST7735_BLACK, 1);
  st7735_drawString(2, 132, "Push: next / save", UI_GREY, ST7735_BLACK, 1);
  st7735_drawString(2, 144, "Hour OFF = delete box", UI_GREY, ST7735_BLACK, 1);
}

void ui_setup_edit_draw_time(int8_t hour, uint8_t minute, uint8_t editing_minute)
{
  char part[4];
  uint16_t x = EDIT_TIME_X;

  st7735_fillRect(0, 40, ST7735_WIDTH, 16, ST7735_BLACK);
  draw_centered(44, editing_minute ? "Set minute" : "Set hour", ST7735_WHITE, 1);

  if (hour < 0)
  {
    st7735_fillRect(0, EDIT_TIME_Y, ST7735_WIDTH, CHAR_H(EDIT_SCALE), ST7735_BLACK);
    draw_centered(EDIT_TIME_Y, "OFF", ST7735_RED, EDIT_SCALE);
    return;
  }
  snprintf(part, sizeof(part), "%02u", (unsigned)hour);
  x = st7735_drawString(x, EDIT_TIME_Y, part, editing_minute ? ST7735_WHITE : ST7735_YELLOW,
                        ST7735_BLACK, EDIT_SCALE);
  x = st7735_drawString(x, EDIT_TIME_Y, ":", ST7735_WHITE, ST7735_BLACK, EDIT_SCALE);
  snprintf(part, sizeof(part), "%02u", (unsigned)minute);
  st7735_drawString(x, EDIT_TIME_Y, part, editing_minute ? ST7735_YELLOW : ST7735_WHITE,
                    ST7735_BLACK, EDIT_SCALE);
}

void ui_setup_edit_draw_message(const char *msg)
{
  st7735_fillRect(0, EDIT_MSG_Y, ST7735_WIDTH, CHAR_H(2), ST7735_BLACK);
  if (msg != NULL && msg[0] != '\0')
  {
    draw_centered(EDIT_MSG_Y, msg, ST7735_RED, 2);
  }
}

/* ---- Run mode ---- */

void ui_run_draw_frame(void)
{
  st7735_fillScreen(ST7735_BLACK);
  st7735_drawString(4, 2, "DoseSense", ST7735_WHITE, ST7735_BLACK, 2);
  st7735_drawString(2, RUN_TODAY_Y, "Today", ST7735_CYAN, ST7735_BLACK, 1);
}

void ui_run_draw_clock(uint8_t hour, uint8_t minute)
{
  char text[8];

  snprintf(text, sizeof(text), "%02u:%02u", (unsigned)hour, (unsigned)minute);
  draw_centered(RUN_CLOCK_Y, text, ST7735_WHITE, 3);
}

void ui_run_draw_date(uint8_t date, uint8_t month, uint8_t year)
{
  char text[12];

  snprintf(text, sizeof(text), "%02u/%02u/20%02u", (unsigned)date, (unsigned)month, (unsigned)year);
  st7735_drawString(2, RUN_DATE_Y, text, ST7735_CYAN, ST7735_BLACK, 1);
}

void ui_run_draw_next(ui_next_kind_t kind, int8_t box, uint8_t hour, uint8_t minute)
{
  char big[8];
  char when[12];
  const char *label;
  uint16_t label_color = ST7735_CYAN;
  uint16_t big_color = ST7735_WHITE;

  st7735_fillRect(0, RUN_NEXT_Y, ST7735_WIDTH, RUN_NEXT_H, ST7735_BLACK);

  switch (kind)
  {
    case UI_TAKE_NOW:
      label = "TAKE NOW!";
      label_color = ST7735_YELLOW;
      big_color = ST7735_YELLOW;
      snprintf(when, sizeof(when), "at %02u:%02u", (unsigned)hour, (unsigned)minute);
      break;
    case UI_DONE_TODAY:
      label = "Done for today";
      label_color = ST7735_GREEN;
      snprintf(when, sizeof(when), "tmrw %02u:%02u", (unsigned)hour, (unsigned)minute);
      break;
    case UI_NO_DOSES:
      draw_centered(RUN_NEXT_Y + 20u, "No pills set", UI_GREY, 1);
      draw_centered(RUN_NEXT_Y + 34u, "Press USER button", UI_GREY, 1);
      return;
    default:
      label = "Next pill";
      snprintf(when, sizeof(when), "at %02u:%02u", (unsigned)hour, (unsigned)minute);
      break;
  }

  draw_centered(RUN_NEXT_Y, label, label_color, 1);
  if (box == DOSE_NO_BOX)
  {
    return;
  }
  snprintf(big, sizeof(big), "Box %u", (unsigned)(box + 1));
  draw_centered(RUN_NEXT_Y + 12u, big, big_color, 3);
  draw_centered(RUN_NEXT_Y + 42u, when, ST7735_WHITE, 2);
}

void ui_run_draw_today(const dose_today_t *today)
{
  for (uint8_t i = 0; i < DOSE_BOX_COUNT; i++)
  {
    uint16_t x = (uint16_t)(1u + i * RUN_BOX_STEP);
    uint16_t fill;
    uint16_t text = ST7735_BLACK;
    char num[2] = { (char)('1' + i), '\0' };

    switch (today->status[i])
    {
      case DOSE_TAKEN:   fill = ST7735_GREEN; break;
      case DOSE_MISSED:  fill = ST7735_RED;   break;
      case DOSE_PENDING: fill = UI_GREY;      break;
      default:           fill = UI_DARK_GREY; text = UI_GREY; break;
    }
    st7735_fillRect(x, RUN_BOXES_Y, RUN_BOX_SIZE, RUN_BOX_SIZE, fill);
    st7735_drawString((uint16_t)(x + 5u), RUN_BOXES_Y + 4u, num, text, fill, 1);
  }
}

void ui_draw_wifi_status(uint8_t up)
{
  st7735_drawString(WIFI_X, RUN_DATE_Y, "WiFi", up ? ST7735_GREEN : ST7735_RED, ST7735_BLACK, 1);
}
