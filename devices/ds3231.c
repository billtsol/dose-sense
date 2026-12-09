#include "ds3231.h"
#include "i2c_bus.h"
#include <stdio.h>
#include <string.h>

/* Register map. Source: DS3231 datasheet, Figure 1 "Timekeeping Registers". */
#define DS3231_REG_SECONDS  0x00u   /* 0x00..0x06: sec, min, hour, day, date, month/century, year (BCD) */
#define DS3231_REG_STATUS   0x0Fu
#define DS3231_REG_TEMP_MSB 0x11u

/* Status register bit 7 OSF: 1 = oscillator stopped at some point, time may be invalid.
   Source: DS3231 datasheet, "Status Register (0Fh)". */
#define DS3231_OSF  0x80u

static HAL_StatusTypeDef last_status = HAL_OK;
static uint8_t osf_at_boot;
static uint8_t time_was_set;

static uint8_t bcd2dec(uint8_t v) { return (uint8_t)((v >> 4) * 10u + (v & 0x0Fu)); }
static uint8_t dec2bcd(uint8_t v) { return (uint8_t)(((v / 10u) << 4) | (v % 10u)); }

static HAL_StatusTypeDef ds_read(uint8_t reg, uint8_t *buf, uint16_t len)
{
  return HAL_I2C_Mem_Read(&hi2c1, I2C_ADDR_DS3231 << 1, reg, I2C_MEMADD_SIZE_8BIT,
                          buf, len, I2C_TIMEOUT_MS);
}

static HAL_StatusTypeDef ds_write(uint8_t reg, uint8_t *buf, uint16_t len)
{
  return HAL_I2C_Mem_Write(&hi2c1, I2C_ADDR_DS3231 << 1, reg, I2C_MEMADD_SIZE_8BIT,
                           buf, len, I2C_TIMEOUT_MS);
}

/* __DATE__ = "Mmm dd yyyy", __TIME__ = "hh:mm:ss" (C11 standard, 6.10.8.1). */
static void build_time(ds3231_time_t *t)
{
  static const char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
  const char *d = __DATE__;
  const char *tm = __TIME__;
  char mon[4] = { d[0], d[1], d[2], '\0' };

  t->month = (uint8_t)((strstr(months, mon) - months) / 3 + 1);
  t->date  = (uint8_t)(((d[4] == ' ') ? 0 : (d[4] - '0')) * 10 + (d[5] - '0'));
  t->year  = (uint8_t)((d[9] - '0') * 10 + (d[10] - '0'));
  t->hour  = (uint8_t)((tm[0] - '0') * 10 + (tm[1] - '0'));
  t->min   = (uint8_t)((tm[3] - '0') * 10 + (tm[4] - '0'));
  t->sec   = (uint8_t)((tm[6] - '0') * 10 + (tm[7] - '0'));
  t->dow   = 1;
}

void ds3231_init(void)
{
  uint8_t status;

  last_status = ds_read(DS3231_REG_STATUS, &status, 1);
  if (last_status != HAL_OK)
  {
    return;
  }

  osf_at_boot = (status & DS3231_OSF) ? 1u : 0u;
  if (osf_at_boot)
  {
    ds3231_time_t t;
    build_time(&t);
    if (ds3231_set_time(&t) == HAL_OK)
    {
      time_was_set = 1;
    }
  }
}

HAL_StatusTypeDef ds3231_get_time(ds3231_time_t *t)
{
  uint8_t r[7];
  HAL_StatusTypeDef st = ds_read(DS3231_REG_SECONDS, r, sizeof(r));
  if (st != HAL_OK)
  {
    return st;
  }

  /* Bit masks from Figure 1: hour bit 6 = 12/24 select (0 = 24 h), month bit 7 = century. */
  t->sec   = bcd2dec(r[0] & 0x7Fu);
  t->min   = bcd2dec(r[1] & 0x7Fu);
  t->hour  = bcd2dec(r[2] & 0x3Fu);
  t->dow   = r[3] & 0x07u;
  t->date  = bcd2dec(r[4] & 0x3Fu);
  t->month = bcd2dec(r[5] & 0x1Fu);
  t->year  = bcd2dec(r[6]);
  return HAL_OK;
}

HAL_StatusTypeDef ds3231_set_time(const ds3231_time_t *t)
{
  uint8_t r[7] = {
    dec2bcd(t->sec), dec2bcd(t->min), dec2bcd(t->hour),   /* hour bit 6 = 0 -> 24 h mode */
    t->dow, dec2bcd(t->date), dec2bcd(t->month), dec2bcd(t->year)
  };
  HAL_StatusTypeDef st = ds_write(DS3231_REG_SECONDS, r, sizeof(r));
  if (st != HAL_OK)
  {
    return st;
  }

  /* Clear OSF after a valid time is written ("Status Register (0Fh)": OSF is cleared by writing 0). */
  uint8_t status;
  st = ds_read(DS3231_REG_STATUS, &status, 1);
  if (st == HAL_OK)
  {
    status &= (uint8_t)~DS3231_OSF;
    st = ds_write(DS3231_REG_STATUS, &status, 1);
  }
  return st;
}

HAL_StatusTypeDef ds3231_get_temp_q(int16_t *temp_q)
{
  uint8_t r[2];
  HAL_StatusTypeDef st = ds_read(DS3231_REG_TEMP_MSB, r, 2);
  if (st != HAL_OK)
  {
    return st;
  }

  /* 0x11 = signed integer part, 0x12 bits 7:6 = fraction in 0.25 C steps.
     Source: DS3231 datasheet, "Temperature Registers (11h-12h)". */
  *temp_q = (int16_t)((int8_t)r[0] * 4 + (r[1] >> 6));
  return HAL_OK;
}

void ds3231_printInfo(void)
{
  ds3231_time_t t;
  int16_t tq;
  uint8_t status;

  last_status = ds3231_get_time(&t);
  if (last_status == HAL_OK) last_status = ds3231_get_temp_q(&tq);
  if (last_status == HAL_OK) last_status = ds_read(DS3231_REG_STATUS, &status, 1);
  if (last_status != HAL_OK)
  {
    printf("[DS3231 clock] ERROR (HAL status %d)\r\n", (int)last_status);
    return;
  }

  /* nano.specs printf has no %f, so print the quarter degrees as integer + fraction. */
  int abs_q = (tq < 0) ? -tq : tq;
  printf("[DS3231 clock] 20%02u-%02u-%02u %02u:%02u:%02u  Temp %s%d.%02d C  OSF=%u%s\r\n",
         t.year, t.month, t.date, t.hour, t.min, t.sec,
         (tq < 0) ? "-" : "", abs_q / 4, (abs_q % 4) * 25,
         (status & DS3231_OSF) ? 1u : 0u,
         time_was_set ? "  (time set from build time at boot)" : "");
}
