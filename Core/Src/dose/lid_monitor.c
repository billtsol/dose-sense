#include "lid_monitor.h"
#include "mcp23017.h"

#define LID_SAMPLE_MS  50u

static uint8_t  open_mask;
static uint8_t  opened_events;
static uint32_t last_sample_ms;

void lid_monitor_init(void)
{
  uint16_t raw = mcp23017_read_open_mask();

  open_mask = (raw == 0xFFFFu) ? 0u : (uint8_t)raw;
  opened_events = 0;
  last_sample_ms = HAL_GetTick();
}

void lid_monitor_poll(void)
{
  if (HAL_GetTick() - last_sample_ms < LID_SAMPLE_MS)
  {
    return;
  }
  last_sample_ms = HAL_GetTick();

  uint16_t raw = mcp23017_read_open_mask();
  if (raw == 0xFFFFu)
  {
    return;
  }
  uint8_t now_open = (uint8_t)raw;
  opened_events |= (uint8_t)(now_open & ~open_mask);
  open_mask = now_open;
}

uint8_t lid_monitor_open_mask(void)
{
  return open_mask;
}

uint8_t lid_monitor_take_opened(void)
{
  uint8_t events = opened_events;

  opened_events = 0;
  return events;
}
