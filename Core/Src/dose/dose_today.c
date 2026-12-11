#include "dose_today.h"
#include "dose_schedule.h"

void dose_today_new_day(dose_today_t *today, const dose_config_t *cfg,
                        uint8_t year, uint8_t month, uint8_t date)
{
  today->year = year;
  today->month = month;
  today->date = date;
  today->summary_sent = 0;
  for (uint8_t i = 0; i < DOSE_BOX_COUNT; i++)
  {
    today->status[i] = cfg->box[i].enabled ? DOSE_PENDING : DOSE_NOT_TRACKED;
  }
}

uint8_t dose_today_is_date(const dose_today_t *today, uint8_t year, uint8_t month, uint8_t date)
{
  return today->year == year && today->month == month && today->date == date;
}

uint8_t dose_today_pending_mask(const dose_today_t *today)
{
  uint8_t mask = 0;

  for (uint8_t i = 0; i < DOSE_BOX_COUNT; i++)
  {
    if (today->status[i] == DOSE_PENDING)
    {
      mask |= (uint8_t)(1u << i);
    }
  }
  return mask;
}

uint8_t dose_today_mark_taken(dose_today_t *today, uint8_t box)
{
  if (today->status[box] != DOSE_PENDING)
  {
    return 0;
  }
  today->status[box] = DOSE_TAKEN;
  return 1;
}

uint8_t dose_today_expire_missed(dose_today_t *today, const dose_config_t *cfg, uint16_t now_min)
{
  uint8_t changed = 0;

  for (uint8_t i = 0; i < DOSE_BOX_COUNT; i++)
  {
    if (today->status[i] == DOSE_PENDING &&
        (!cfg->box[i].enabled || now_min >= dose_schedule_window_end(cfg, i)))
    {
      today->status[i] = cfg->box[i].enabled ? DOSE_MISSED : DOSE_NOT_TRACKED;
      changed = 1;
    }
  }
  return changed;
}

uint8_t dose_today_apply_config_change(dose_today_t *today, const dose_config_t *old_cfg,
                                       const dose_config_t *new_cfg, uint16_t now_min)
{
  uint8_t changed = 0;

  for (uint8_t i = 0; i < DOSE_BOX_COUNT; i++)
  {
    if (!dose_config_box_changed(old_cfg, new_cfg, i))
    {
      continue;
    }
    uint8_t status = DOSE_PENDING;
    if (!new_cfg->box[i].enabled ||
        dose_schedule_window_state(new_cfg, i, now_min) == DOSE_WINDOW_CLOSED)
    {
      status = DOSE_NOT_TRACKED;
    }
    if (today->status[i] != status)
    {
      today->status[i] = status;
      changed = 1;
    }
  }

  if (changed && dose_today_pending_mask(today))
  {
    today->summary_sent = 0;
  }
  return changed;
}

uint8_t dose_today_all_resolved(const dose_today_t *today)
{
  uint8_t tracked = 0;

  for (uint8_t i = 0; i < DOSE_BOX_COUNT; i++)
  {
    if (today->status[i] == DOSE_PENDING)
    {
      return 0;
    }
    if (today->status[i] == DOSE_TAKEN || today->status[i] == DOSE_MISSED)
    {
      tracked = 1;
    }
  }
  return tracked;
}

char dose_today_status_char(const dose_today_t *today, uint8_t box)
{
  switch (today->status[box])
  {
    case DOSE_TAKEN:   return 'T';
    case DOSE_MISSED:  return 'M';
    case DOSE_PENDING: return 'P';
    default:           return '-';
  }
}
