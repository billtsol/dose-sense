#include "encoder.h"
#include <stdio.h>

#define ENC_SW_DEBOUNCE_MS   30u
/* EC11 type: one detent = one full quadrature cycle = 4 state changes. */
#define ENC_STEPS_PER_DETENT 4

extern SPI_HandleTypeDef hspi1;

/* Index = (previous AB << 2) | current AB. +1 / -1 for a valid Gray-code step, 0 for no
   change or an invalid (bounced) jump. Quadrature output: EC11 datasheet, "Output waveform". */
static const int8_t enc_table[16] = {
   0, -1,  1,  0,
   1,  0,  0, -1,
  -1,  0,  0,  1,
   0,  1, -1,  0
};

static uint8_t  prev_ab;
static int8_t   acc;
static int32_t  position;

static uint8_t  sw_stable, sw_last_raw;
static uint32_t sw_change_ms;
static uint32_t sw_count;

static uint8_t read_ab(void)
{
  return (uint8_t)(((HAL_GPIO_ReadPin(ENC_A_PORT, ENC_A_PIN) == GPIO_PIN_SET) << 1) |
                    (HAL_GPIO_ReadPin(ENC_B_PORT, ENC_B_PIN) == GPIO_PIN_SET));
}

static uint8_t read_sw(void)
{
  return HAL_GPIO_ReadPin(ENC_SW_PORT, ENC_SW_PIN) == GPIO_PIN_RESET;
}

void encoder_init(void)
{
  GPIO_InitTypeDef gpio = {0};

  /* HAL_SPI_DeInit -> HAL_SPI_MspDeInit returns PA5/PA6/PA7 to their reset (analog) state. */
  HAL_SPI_DeInit(&hspi1);

  gpio.Pin  = ENC_A_PIN | ENC_B_PIN | ENC_SW_PIN;
  gpio.Mode = GPIO_MODE_INPUT;
  gpio.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &gpio);

  prev_ab = read_ab();
  sw_last_raw = sw_stable = read_sw();
  sw_change_ms = HAL_GetTick();
}

void encoder_poll(void)
{
  uint8_t ab = read_ab();
  if (ab != prev_ab)
  {
    acc += enc_table[(prev_ab << 2) | ab];
    prev_ab = ab;
    if (acc >= ENC_STEPS_PER_DETENT)       { acc = 0; position++; }
    else if (acc <= -ENC_STEPS_PER_DETENT) { acc = 0; position--; }
  }

  uint8_t raw = read_sw();
  if (raw != sw_last_raw)
  {
    sw_last_raw = raw;
    sw_change_ms = HAL_GetTick();
  }
  else if (raw != sw_stable && HAL_GetTick() - sw_change_ms >= ENC_SW_DEBOUNCE_MS)
  {
    sw_stable = raw;
    if (sw_stable)
    {
      sw_count++;
    }
  }
}

int32_t encoder_take_delta(void)
{
  static int32_t taken_position;
  int32_t delta = position - taken_position;

  taken_position = position;
  return delta;
}

uint8_t encoder_take_press(void)
{
  static uint32_t taken_count;

  if (sw_count == taken_count)
  {
    return 0;
  }
  taken_count = sw_count;
  return 1;
}

void encoder_printInfo(void)
{
  printf("[ENCODER rotation button] pos=%ld  CLK=%u DT=%u  SW=%s presses=%lu\r\n",
         (long)position, (prev_ab >> 1) & 1u, prev_ab & 1u,
         sw_stable ? "PRESSED" : "released", (unsigned long)sw_count);
}
