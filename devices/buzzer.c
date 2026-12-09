#include "buzzer.h"
#include <stdio.h>

#define BUZZER_QUIET_MS  10000u
#define BUZZER_ON_MS       500u

static uint32_t last_beep_ms;
static uint32_t on_since_ms;
static uint32_t beep_count;
static uint8_t  sounding;

void buzzer_init(void)
{
  HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);
  last_beep_ms = HAL_GetTick();
  sounding = 0;
}

void buzzer_poll(void)
{
  uint32_t now = HAL_GetTick();

  if (sounding)
  {
    if (now - on_since_ms >= BUZZER_ON_MS)
    {
      HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);
      sounding = 0;
      last_beep_ms = now;   /* the 10 s of quiet start when the beep ends */
    }
    return;
  }

  if (now - last_beep_ms >= BUZZER_QUIET_MS)
  {
    on_since_ms = now;
    sounding = 1;
    beep_count++;
    HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_SET);
  }
}

void buzzer_printInfo(void)
{
  printf("[BUZZER beep] %s  quiet 10 s, beep 0.5 s  count=%lu\r\n",
         sounding ? "BEEP" : "quiet", (unsigned long)beep_count);
}
