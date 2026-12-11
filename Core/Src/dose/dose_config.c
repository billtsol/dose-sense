#include "dose_config.h"

uint16_t dose_time_to_minutes(uint8_t hour, uint8_t minute)
{
  return (uint16_t)(hour * 60u + minute);
}

uint16_t dose_box_minutes(const dose_config_t *cfg, uint8_t box)
{
  return dose_time_to_minutes(cfg->box[box].hour, cfg->box[box].minute);
}

void dose_config_clear(dose_config_t *cfg)
{
  for (uint8_t i = 0; i < DOSE_BOX_COUNT; i++)
  {
    cfg->box[i].enabled = 0;
    cfg->box[i].hour = 0;
    cfg->box[i].minute = 0;
  }
}

uint8_t dose_config_count_enabled(const dose_config_t *cfg)
{
  uint8_t count = 0;

  for (uint8_t i = 0; i < DOSE_BOX_COUNT; i++)
  {
    if (cfg->box[i].enabled)
    {
      count++;
    }
  }
  return count;
}

int8_t dose_config_find_box_at(const dose_config_t *cfg, uint8_t hour, uint8_t minute, int8_t skip_box)
{
  for (uint8_t i = 0; i < DOSE_BOX_COUNT; i++)
  {
    if ((int8_t)i != skip_box && cfg->box[i].enabled &&
        cfg->box[i].hour == hour && cfg->box[i].minute == minute)
    {
      return (int8_t)i;
    }
  }
  return DOSE_NO_BOX;
}

uint8_t dose_config_box_changed(const dose_config_t *a, const dose_config_t *b, uint8_t box)
{
  const dose_box_t *x = &a->box[box];
  const dose_box_t *y = &b->box[box];

  if (x->enabled != y->enabled)
  {
    return 1;
  }
  return x->enabled && (x->hour != y->hour || x->minute != y->minute);
}
