#include "dose_alerts.h"
#include "buzzer.h"
#include "led.h"

#define REMINDER_BEEPS     3u
#define REMINDER_STEP_MS   1000u   /* 1 s beep, then 1 s silence */

static uint8_t  reminder_active;
static uint32_t reminder_start_ms;
static uint8_t  wrong_box_open;

void alerts_init(void)
{
  alerts_all_off();
}

void alerts_start_reminder(void)
{
  reminder_active = 1;
  reminder_start_ms = HAL_GetTick();
}

void alerts_set_wrong_box(uint8_t on)
{
  wrong_box_open = on ? 1u : 0u;
  led_red_set(wrong_box_open);
}

void alerts_set_correct_box(uint8_t on)
{
  led_green_set(on ? 1u : 0u);
}

void alerts_all_off(void)
{
  reminder_active = 0;
  wrong_box_open = 0;
  led_red_set(0);
  led_green_set(0);
  buzzer_set(0);
}

/* 1 while the reminder pattern is in one of its "beep" seconds. */
static uint8_t reminder_beep_now(void)
{
  if (!reminder_active)
  {
    return 0;
  }
  uint32_t step = (HAL_GetTick() - reminder_start_ms) / REMINDER_STEP_MS;
  if (step >= REMINDER_BEEPS * 2u - 1u)
  {
    reminder_active = 0;
    return 0;
  }
  return (step % 2u) == 0u;
}

void alerts_poll(void)
{
  buzzer_set(wrong_box_open || reminder_beep_now());
}
