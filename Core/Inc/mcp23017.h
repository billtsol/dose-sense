#ifndef MCP23017_H
#define MCP23017_H

#include "main.h"

/* MCP23017 datasheet (DS20001952C):
   https://ww1.microchip.com/downloads/en/DeviceDoc/20001952C.pdf
   A3144 Hall sensor datasheet (Allegro A3141-A3144):
   https://www.allegromicro.com/-/media/files/datasheets/a3141-2-3-4-datasheet.ashx */

#define MCP_SLOT_COUNT  7u   /* Slot 1..7 -> GPA0..GPA6; GPA7 and port B are unused */

void     mcp23017_init(void);
/* 7-bit mask, bit i = slot i+1, 1 = lid open. Returns 0xFFFF on I2C error. */
uint16_t mcp23017_read_open_mask(void);
void     mcp23017_printInfo(void);

#endif
