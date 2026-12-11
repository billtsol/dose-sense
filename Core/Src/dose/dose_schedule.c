#include "dose_schedule.h"

uint16_t dose_schedule_window_start(const dose_config_t *cfg, uint8_t box)
{
  uint16_t t = dose_box_minutes(cfg, box);

  return (t >= DOSE_REMINDER_MIN) ? (uint16_t)(t - DOSE_REMINDER_MIN) : 0u;
}

uint16_t dose_schedule_window_end(const dose_config_t *cfg, uint8_t box)
{
  uint16_t t = dose_box_minutes(cfg, box);
  uint16_t end = (uint16_t)(t + DOSE_WINDOW_AFTER_MIN);

  if (end > DOSE_MINUTES_PER_DAY)
  {
    end = DOSE_MINUTES_PER_DAY;
  }

  /* Cut the window where the next dose's window starts, but keep at least the dose minute. */
  for (uint8_t i = 0; i < DOSE_BOX_COUNT; i++)
  {
    if (i == box || !cfg->box[i].enabled || dose_box_minutes(cfg, i) <= t)
    {
      continue;
    }
    uint16_t next_start = dose_schedule_window_start(cfg, i);
    if (next_start < end)
    {
      end = next_start;
    }
  }
  if (end <= t)
  {
    end = (uint16_t)(t + 1u);
  }
  return end;
}

dose_window_t dose_schedule_window_state(const dose_config_t *cfg, uint8_t box, uint16_t now_min)
{
  if (now_min < dose_schedule_window_start(cfg, box))
  {
    return DOSE_WINDOW_UPCOMING;
  }
  if (now_min < dose_box_minutes(cfg, box))
  {
    return DOSE_WINDOW_REMINDER;
  }
  if (now_min < dose_schedule_window_end(cfg, box))
  {
    return DOSE_WINDOW_OPEN;
  }
  return DOSE_WINDOW_CLOSED;
}

/* Earliest-time box that is enabled, pending and accepted by the filter. */
static int8_t find_earliest(const dose_config_t *cfg, uint8_t pending_mask, uint16_t now_min,
                            uint8_t only_active)
{
  int8_t best = DOSE_NO_BOX;

  for (uint8_t i = 0; i < DOSE_BOX_COUNT; i++)
  {
    if (!cfg->box[i].enabled || !(pending_mask & (1u << i)))
    {
      continue;
    }
    dose_window_t w = dose_schedule_window_state(cfg, i, now_min);
    if (w == DOSE_WINDOW_CLOSED || (only_active && w == DOSE_WINDOW_UPCOMING))
    {
      continue;
    }
    if (best == DOSE_NO_BOX || dose_box_minutes(cfg, i) < dose_box_minutes(cfg, (uint8_t)best))
    {
      best = (int8_t)i;
    }
  }
  return best;
}

int8_t dose_schedule_find_active_box(const dose_config_t *cfg, uint8_t pending_mask, uint16_t now_min)
{
  return find_earliest(cfg, pending_mask, now_min, 1u);
}

int8_t dose_schedule_find_next_box(const dose_config_t *cfg, uint8_t pending_mask, uint16_t now_min)
{
  return find_earliest(cfg, pending_mask, now_min, 0u);
}

int8_t dose_schedule_first_box_of_day(const dose_config_t *cfg)
{
  return find_earliest(cfg, DOSE_ALL_BOXES_MASK, 0u, 0u);
}
