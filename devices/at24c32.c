#include "at24c32.h"
#include "i2c_bus.h"
#include <stdio.h>
#include <string.h>

/* Last page of the memory (0x0FE0..0x0FFF) */
#define AT24C32_TEST_ADDR  0x0FE0u

/* Self-timed write cycle tWR = 10 ms max. Source: AT24C32 datasheet. */
#define AT24C32_TWR_MS     10u

static HAL_StatusTypeDef last_status = HAL_OK;
static int selftest_result = -1;   /* -1 = not run, 0 = FAIL, 1 = PASS */

HAL_StatusTypeDef at24c32_read(uint16_t mem_addr, uint8_t *buf, uint16_t len)
{
  /* "Random Read": device address, two word-address bytes (high first), repeated start, read.
     Source: AT24C32 datasheet, "Read Operations" and "Device Addressing" (12-bit address). */
  return HAL_I2C_Mem_Read(&hi2c1, I2C_ADDR_AT24C32 << 1, mem_addr, I2C_MEMADD_SIZE_16BIT,
                          buf, len, I2C_TIMEOUT_MS);
}

HAL_StatusTypeDef at24c32_write(uint16_t mem_addr, const uint8_t *buf, uint16_t len)
{
  HAL_StatusTypeDef st = HAL_I2C_Mem_Write(&hi2c1, I2C_ADDR_AT24C32 << 1, mem_addr,
                                           I2C_MEMADD_SIZE_16BIT, (uint8_t *)buf, len,
                                           I2C_TIMEOUT_MS);
  if (st != HAL_OK)
  {
    return st;
  }

  /* "Acknowledge Polling": the device does not ACK its address until the write cycle ends.
     Source: AT24C32 datasheet, "Write Operations". */
  return HAL_I2C_IsDeviceReady(&hi2c1, I2C_ADDR_AT24C32 << 1, AT24C32_TWR_MS, AT24C32_TWR_MS * 2u);
}

void at24c32_selftest(void)
{
  static const uint8_t pattern[4] = { 0xD0, 0x5E, 0xA5, 0x5A };
  uint8_t readback[sizeof(pattern)] = { 0 };

  last_status = at24c32_write(AT24C32_TEST_ADDR, pattern, sizeof(pattern));
  if (last_status == HAL_OK)
  {
    last_status = at24c32_read(AT24C32_TEST_ADDR, readback, sizeof(readback));
  }
  selftest_result = (last_status == HAL_OK && memcmp(pattern, readback, sizeof(pattern)) == 0);
}

void at24c32_printInfo(void)
{
  uint8_t buf[16];

  last_status = at24c32_read(0x0000, buf, sizeof(buf));
  if (last_status != HAL_OK)
  {
    printf("[AT24C32 memory] ERROR (HAL status %d)\r\n", (int)last_status);
    return;
  }

  printf("[AT24C32 memory] 0x0000:");
  for (unsigned i = 0; i < sizeof(buf); i++)
  {
    printf(" %02X", buf[i]);
  }
  printf("  selftest@0x%04X %s\r\n", AT24C32_TEST_ADDR,
         selftest_result < 0 ? "not run" :
         (selftest_result ? "PASS" : "FAIL (write did not stick)"));
}
