#include "led.h"
#include <stdio.h>

static uint8_t green_on;
static uint8_t red_on;

void led_init(void)
{
  led_green_set(0);
  led_red_set(0);
}

void led_green_set(uint8_t on)
{
  green_on = on ? 1u : 0u;
  HAL_GPIO_WritePin(LED_GREEN_GPIO_Port, LED_GREEN_Pin, green_on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void led_red_set(uint8_t on)
{
  red_on = on ? 1u : 0u;
  HAL_GPIO_WritePin(LED_RED_GPIO_Port, LED_RED_Pin, red_on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void led_printInfo(void)
{
  printf("[LED status] green(D5/PB4)=%s  red(D10/PA2)=%s\r\n",
         green_on ? "ON" : "off", red_on ? "ON" : "off");
}
