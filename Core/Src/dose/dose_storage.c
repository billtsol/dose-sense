#include "dose_storage.h"
#include "at24c32.h"
#include <stdio.h>

#define CONFIG_ADDR     0x0000u
#define CONFIG_MAGIC    0xD05Eu
#define CONFIG_VERSION  1u
#define CONFIG_SIZE     (2u + 1u + DOSE_BOX_COUNT * 3u + 2u)

#define TODAY_ADDR      0x0020u
#define TODAY_MAGIC     0xDA7Eu
#define TODAY_VERSION   1u
#define TODAY_SIZE      (2u + 1u + 3u + DOSE_BOX_COUNT + 1u + 2u)

_Static_assert(CONFIG_SIZE <= AT24C32_PAGE_SIZE, "setup record must fit in one EEPROM page");
_Static_assert(TODAY_SIZE <= AT24C32_PAGE_SIZE, "today record must fit in one EEPROM page");

/* CRC-16/CCITT-FALSE (poly 0x1021, init 0xFFFF). */
static uint16_t crc16(const uint8_t *data, uint16_t len)
{
  uint16_t crc = 0xFFFFu;

  for (uint16_t i = 0; i < len; i++)
  {
    crc ^= (uint16_t)(data[i] << 8);
    for (uint8_t b = 0; b < 8; b++)
    {
      crc = (crc & 0x8000u) ? (uint16_t)((crc << 1) ^ 0x1021u) : (uint16_t)(crc << 1);
    }
  }
  return crc;
}

/* Writes magic + version at the start and the CRC at the end of a record buffer. */
static void seal_record(uint8_t *buf, uint16_t size, uint16_t magic, uint8_t version)
{
  buf[0] = (uint8_t)(magic & 0xFFu);
  buf[1] = (uint8_t)(magic >> 8);
  buf[2] = version;
  uint16_t crc = crc16(buf, (uint16_t)(size - 2u));
  buf[size - 2u] = (uint8_t)(crc & 0xFFu);
  buf[size - 1u] = (uint8_t)(crc >> 8);
}

/* Reads a record and checks magic, version and CRC. Returns 1 if valid. */
static uint8_t read_record(uint16_t addr, uint8_t *buf, uint16_t size, uint16_t magic, uint8_t version)
{
  if (at24c32_read(addr, buf, size) != HAL_OK)
  {
    return 0;
  }
  uint16_t stored_magic = (uint16_t)(buf[0] | (buf[1] << 8));
  uint16_t stored_crc = (uint16_t)(buf[size - 2u] | (buf[size - 1u] << 8));
  return stored_magic == magic && buf[2] == version &&
         stored_crc == crc16(buf, (uint16_t)(size - 2u));
}

uint8_t dose_storage_load_config(dose_config_t *cfg)
{
  uint8_t buf[CONFIG_SIZE];

  dose_config_clear(cfg);
  if (!read_record(CONFIG_ADDR, buf, CONFIG_SIZE, CONFIG_MAGIC, CONFIG_VERSION))
  {
    printf("[STORAGE] no valid setup in EEPROM\r\n");
    return 0;
  }
  for (uint8_t i = 0; i < DOSE_BOX_COUNT; i++)
  {
    const uint8_t *p = &buf[3u + i * 3u];
    if (p[1] > 23u || p[2] > 59u)
    {
      dose_config_clear(cfg);
      return 0;
    }
    cfg->box[i].enabled = p[0] ? 1u : 0u;
    cfg->box[i].hour = p[1];
    cfg->box[i].minute = p[2];
  }
  return 1;
}

HAL_StatusTypeDef dose_storage_save_config(const dose_config_t *cfg)
{
  uint8_t buf[CONFIG_SIZE];

  for (uint8_t i = 0; i < DOSE_BOX_COUNT; i++)
  {
    uint8_t *p = &buf[3u + i * 3u];
    p[0] = cfg->box[i].enabled;
    p[1] = cfg->box[i].hour;
    p[2] = cfg->box[i].minute;
  }
  seal_record(buf, CONFIG_SIZE, CONFIG_MAGIC, CONFIG_VERSION);
  HAL_StatusTypeDef st = at24c32_write(CONFIG_ADDR, buf, CONFIG_SIZE);
  if (st != HAL_OK)
  {
    printf("[STORAGE] setup write failed (%d)\r\n", (int)st);
  }
  return st;
}

uint8_t dose_storage_load_today(dose_today_t *today)
{
  uint8_t buf[TODAY_SIZE];

  if (!read_record(TODAY_ADDR, buf, TODAY_SIZE, TODAY_MAGIC, TODAY_VERSION))
  {
    return 0;
  }
  today->year = buf[3];
  today->month = buf[4];
  today->date = buf[5];
  for (uint8_t i = 0; i < DOSE_BOX_COUNT; i++)
  {
    today->status[i] = (buf[6u + i] <= DOSE_NOT_TRACKED) ? buf[6u + i] : DOSE_NOT_TRACKED;
  }
  today->summary_sent = buf[6u + DOSE_BOX_COUNT] ? 1u : 0u;
  return 1;
}

HAL_StatusTypeDef dose_storage_save_today(const dose_today_t *today)
{
  uint8_t buf[TODAY_SIZE];

  buf[3] = today->year;
  buf[4] = today->month;
  buf[5] = today->date;
  for (uint8_t i = 0; i < DOSE_BOX_COUNT; i++)
  {
    buf[6u + i] = today->status[i];
  }
  buf[6u + DOSE_BOX_COUNT] = today->summary_sent;
  seal_record(buf, TODAY_SIZE, TODAY_MAGIC, TODAY_VERSION);
  HAL_StatusTypeDef st = at24c32_write(TODAY_ADDR, buf, TODAY_SIZE);
  if (st != HAL_OK)
  {
    printf("[STORAGE] today write failed (%d)\r\n", (int)st);
  }
  return st;
}
