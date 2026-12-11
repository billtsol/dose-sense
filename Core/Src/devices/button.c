#include "button.h"
#include <stdio.h>

/* Mechanical contact bounce is a few ms; 30 ms is a safe software debounce time. */
#define BUTTON_DEBOUNCE_MS  30u

static uint8_t  stable_pressed;
static uint8_t  last_raw;
static uint32_t last_change_ms;
static uint32_t press_count;

static uint8_t read_raw(void)
{
  return HAL_GPIO_ReadPin(BUTTON_EXTI13_GPIO_Port, BUTTON_EXTI13_Pin) == GPIO_PIN_RESET;
}

void button_init(void)
{
  last_raw = stable_pressed = read_raw();
  last_change_ms = HAL_GetTick();
}

void button_poll(void)
{
  uint8_t raw = read_raw();

  if (raw != last_raw)
  {
    last_raw = raw;
    last_change_ms = HAL_GetTick();
  }
  else if (raw != stable_pressed && HAL_GetTick() - last_change_ms >= BUTTON_DEBOUNCE_MS)
  {
    stable_pressed = raw;
    if (stable_pressed)
    {
      press_count++;
    }
  }
}

uint8_t button_take_press(void)
{
  static uint32_t taken_count;

  if (press_count == taken_count)
  {
    return 0;
  }
  taken_count = press_count;
  return 1;
}

void button_printInfo(void)
{
  printf("[BUTTON pill button] %s  presses=%lu\r\n",
         stable_pressed ? "PRESSED" : "released", (unsigned long)press_count);
}
