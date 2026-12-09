#include "mcp23017.h"
#include "i2c_bus.h"
#include <stdio.h>

/* Register addresses with IOCON.BANK = 0 (power-on default).
   Source: MCP23017 datasheet DS20001952C, Table 3-1 "Control Register Summary (IOCON.BANK = 0)". */
#define MCP_IODIRA    0x00u
#define MCP_IODIRB    0x01u
#define MCP_IPOLA     0x02u
#define MCP_IPOLB     0x03u
#define MCP_GPINTENA  0x04u
#define MCP_GPINTENB  0x05u
#define MCP_INTCONA   0x08u
#define MCP_INTCONB   0x09u
#define MCP_IOCON     0x0Au
#define MCP_GPPUA     0x0Cu
#define MCP_GPPUB     0x0Du
#define MCP_INTCAPA   0x10u
#define MCP_GPIOA     0x12u

/* IOCON bit 6 MIRROR = 1: INTA and INTB are internally connected.
   Bit 2 ODR = 0, bit 1 INTPOL = 0: INT pins are active-low push-pull.
   Source: DS20001952C, Register 3-6 "IOCON". */
#define MCP_IOCON_MIRROR  0x40u

static HAL_StatusTypeDef last_status = HAL_OK;
static uint8_t raw_gpio[2];

static HAL_StatusTypeDef mcp_write(uint8_t reg, uint8_t val)
{
  return HAL_I2C_Mem_Write(&hi2c1, I2C_ADDR_MCP23017 << 1, reg, I2C_MEMADD_SIZE_8BIT,
                           &val, 1, I2C_TIMEOUT_MS);
}

static HAL_StatusTypeDef mcp_read(uint8_t reg, uint8_t *buf, uint16_t len)
{
  return HAL_I2C_Mem_Read(&hi2c1, I2C_ADDR_MCP23017 << 1, reg, I2C_MEMADD_SIZE_8BIT,
                          buf, len, I2C_TIMEOUT_MS);
}

void mcp23017_init(void)
{
  HAL_StatusTypeDef st = HAL_OK;

  st |= mcp_write(MCP_IOCON, MCP_IOCON_MIRROR);
  /* IODIR bit = 1 -> input (Register 3-1). */
  st |= mcp_write(MCP_IODIRA, 0xFF);
  st |= mcp_write(MCP_IODIRB, 0xFF);
  /* IPOL bit = 0 -> GPIO register reflects the same logic state as the pin (Register 3-2). */
  st |= mcp_write(MCP_IPOLA, 0x00);
  st |= mcp_write(MCP_IPOLB, 0x00);
  /* GPPU bit = 1 -> 100 kOhm pull-up enabled (Register 3-7). The A3144 output is open-collector. */
  st |= mcp_write(MCP_GPPUA, 0xFF);
  st |= mcp_write(MCP_GPPUB, 0xFF);
  /* INTCON bit = 0 -> interrupt on change from the previous pin value (Register 3-5). */
  st |= mcp_write(MCP_INTCONA, 0x00);
  st |= mcp_write(MCP_INTCONB, 0x00);
  /* GPINTEN bit = 1 -> interrupt-on-change enabled (Register 3-3). Slot 9 uses only GPB0. */
  st |= mcp_write(MCP_GPINTENA, 0xFF);
  st |= mcp_write(MCP_GPINTENB, 0x01);

  /* Reading INTCAP clears a pending interrupt (Section 3.6.4 "Interrupt Logic"). */
  uint8_t dummy[2];
  st |= mcp_read(MCP_INTCAPA, dummy, 2);

  last_status = st;
}

uint16_t mcp23017_read_open_mask(void)
{
  /* GPIOA (0x12) and GPIOB (0x13) are read in one sequential transfer;
     IOCON.SEQOP = 0 lets the address pointer auto-increment (Register 3-6). */
  last_status = mcp_read(MCP_GPIOA, raw_gpio, 2);
  if (last_status != HAL_OK)
  {
    return 0xFFFF;
  }

  /* A3144: output is LOW (transistor ON) when a South pole is near.
     Source: A3141-A3144 datasheet, "Transfer characteristics" (B > BOP -> output ON).
     Magnet near = lid closed = 0, so invert to get 1 = lid open. */
  uint16_t raw = (uint16_t)(raw_gpio[0] | ((raw_gpio[1] & 0x01u) << 8));
  return (uint16_t)(~raw) & 0x01FFu;
}

void mcp23017_printInfo(void)
{
  uint16_t open = mcp23017_read_open_mask();

  if (open == 0xFFFF)
  {
    printf("[MCP23017 lid sensor] ERROR (HAL status %d)\r\n", (int)last_status);
    return;
  }

  printf("[MCP23017 lid sensor] GPIOA=0x%02X GPIOB=0x%02X open_mask=0x%03X INTA(PD14)=%s\r\n",
         raw_gpio[0], raw_gpio[1], open,
         HAL_GPIO_ReadPin(MCP_INT_GPIO_Port, MCP_INT_Pin) == GPIO_PIN_SET ? "HIGH" : "LOW");

  printf("           ");
  for (unsigned s = 0; s < MCP_SLOT_COUNT; s++)
  {
    printf("S%u:%s ", s + 1, (open & (1u << s)) ? "OPEN" : "closed");
  }
  printf("\r\n");
}
