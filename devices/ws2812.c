#include "ws2812.h"
#include <stdio.h>

/* High time in TIM2 ticks. 48/150 * 1.25 us = 0.40 us, 96/150 * 1.25 us = 0.80 us. */
#define WS2812_DUTY0   48u
#define WS2812_DUTY1   96u
/* 80 periods of duty 0 = 100 us low, above the 50 us reset of the WS2812B. */
#define WS2812_RESET   80u
/* One leading 0: the first compare copies the next duty into the preload register,
   so the buffer is shown one period late. */
#define WS2812_FRAME   (1u + (WS2812_LED_COUNT * 24u) + WS2812_RESET)
/* Peak channel value. Full 255 would pull too much from the board 5V pin. */
#define WS2812_LEVEL   80u

static uint32_t frame[WS2812_FRAME];
static volatile uint8_t busy;
static uint8_t hue;
static uint32_t last_step;

static void color_from_hue(uint8_t h, uint8_t *r, uint8_t *g, uint8_t *b)
{
  uint8_t region = (uint8_t)(h / 43u);
  uint8_t rem = (uint8_t)((h - (uint8_t)(region * 43u)) * 6u);
  uint8_t up = (uint8_t)((rem * WS2812_LEVEL) / 255u);
  uint8_t down = (uint8_t)(((255u - rem) * WS2812_LEVEL) / 255u);

  switch (region)
  {
    case 0: *r = WS2812_LEVEL; *g = up;            *b = 0;            break;
    case 1: *r = down;         *g = WS2812_LEVEL;  *b = 0;            break;
    case 2: *r = 0;            *g = WS2812_LEVEL;  *b = up;           break;
    case 3: *r = 0;            *g = down;          *b = WS2812_LEVEL; break;
    case 4: *r = up;           *g = 0;             *b = WS2812_LEVEL; break;
    default:*r = WS2812_LEVEL; *g = 0;             *b = down;         break;
  }
}

static void show(uint8_t pixels[][3])
{
  uint32_t n = 0;

  if (busy)
  {
    return;
  }

  frame[n++] = 0;
  for (uint16_t i = 0; i < WS2812_LED_COUNT; i++)
  {
    /* Wire order is green, red, blue, most significant bit first. */
    uint8_t seq[3] = { pixels[i][1], pixels[i][0], pixels[i][2] };
    for (unsigned c = 0; c < 3u; c++)
    {
      for (int bit = 7; bit >= 0; bit--)
      {
        frame[n++] = (seq[c] & (1u << bit)) ? WS2812_DUTY1 : WS2812_DUTY0;
      }
    }
  }
  while (n < WS2812_FRAME)
  {
    frame[n++] = 0;
  }

  __HAL_TIM_DISABLE(&htim2);
  htim2.Instance->CNT = 0;
  htim2.Instance->CCR1 = 0;
  __HAL_TIM_CLEAR_FLAG(&htim2, TIM_FLAG_CC1);
  __HAL_TIM_DISABLE_DMA(&htim2, TIM_DMA_CC1);

  busy = 1;
  if (HAL_TIM_PWM_Start_DMA(&htim2, TIM_CHANNEL_1, frame, WS2812_FRAME) != HAL_OK)
  {
    busy = 0;
  }
}

void HAL_TIM_PWM_PulseFinishedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance != TIM2)
  {
    return;
  }
  /* Leave the timer running with duty 0 so DIN stays low (the latch / reset). */
  __HAL_TIM_DISABLE_DMA(htim, TIM_DMA_CC1);
  htim->Instance->CCR1 = 0;
  busy = 0;
}

void ws2812_init(void)
{
  busy = 0;
  hue = 0;
  last_step = 0;
}

void ws2812_poll(void)
{
  uint8_t pixels[WS2812_LED_COUNT][3];

  if (busy || (HAL_GetTick() - last_step) < 30u)
  {
    return;
  }
  last_step = HAL_GetTick();
  hue = (uint8_t)(hue + 3u);

  for (uint16_t i = 0; i < WS2812_LED_COUNT; i++)
  {
    color_from_hue((uint8_t)(hue + (uint8_t)(i * (256u / WS2812_LED_COUNT))),
                   &pixels[i][0], &pixels[i][1], &pixels[i][2]);
  }
  show(pixels);
}

void ws2812_printInfo(void)
{
  printf("[WS2812 color leds] rainbow, %u pixels, D9/PA15\r\n",
         (unsigned)WS2812_LED_COUNT);
}
