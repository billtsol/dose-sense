/* Shared I2C1 helpers for DoseSense peripherals on PB8/PB9.
 * i2c_bus_scan()   - probes the bus once and records which 7-bit addresses ACK.
 * i2c_bus_printInfo() - prints the last scan (call scan again if hardware may have changed). */


#include "i2c_bus.h"
#include <stdio.h>

/* Valid 7-bit address range 0x08..0x77; 0x00-0x07 and 0x78-0x7F are reserved
   (NXP UM10204 I2C-bus specification, Table 4 "Reserved addresses"). */
#define I2C_FIRST_ADDR  0x08u
#define I2C_LAST_ADDR   0x77u

/* Last scan result: found[addr] is 1 if that address responded to IsDeviceReady. */
static uint8_t found[I2C_LAST_ADDR + 1];
static uint8_t found_count;

static const struct { uint8_t addr; const char *name; } expected[] = {
  { I2C_ADDR_MCP23017, "MCP23017" },
  { I2C_ADDR_SH1106,   "SH1106 OLED" },
  { I2C_ADDR_AT24C32,  "AT24C32 EEPROM" },
  { I2C_ADDR_DS3231,   "DS3231 RTC" },
};

/* Walk every valid 7-bit address. HAL_I2C_IsDeviceReady sends the address and
 * expects ACK; addr<<1 because HAL uses the 8-bit write address form. */
void i2c_bus_scan(void)
{
  found_count = 0;
  for (uint8_t addr = I2C_FIRST_ADDR; addr <= I2C_LAST_ADDR; addr++)
  {
    found[addr] = (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(addr << 1), 2, 5) == HAL_OK);
    if (found[addr])
    {
      found_count++;
    }
  }
}

/* Does not touch the bus; only prints what the last i2c_bus_scan() stored.
 * The expected[] list is our BOM — OK/MISSING is the quick wiring check. */
void i2c_bus_printInfo(void)
{
  printf("[I2C1] %u device(s):", found_count);
  for (uint8_t addr = I2C_FIRST_ADDR; addr <= I2C_LAST_ADDR; addr++)
  {
    if (found[addr])
    {
      printf(" 0x%02X", addr);
    }
  }
  printf("\r\n");

  for (unsigned i = 0; i < sizeof(expected) / sizeof(expected[0]); i++)
  {
    printf("       0x%02X %-15s %s\r\n", expected[i].addr, expected[i].name,
           found[expected[i].addr] ? "OK" : "MISSING");
  }
}
