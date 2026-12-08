#ifndef AT24C32_H
#define AT24C32_H

#include "main.h"

/* AT24C32 datasheet: https://ww1.microchip.com/downloads/en/DeviceDoc/doc0180.pdf */

#define AT24C32_SIZE       4096u   /* 32 Kbit = 4096 x 8 */
#define AT24C32_PAGE_SIZE  32u     /* "Page Write": 32-byte pages */

HAL_StatusTypeDef at24c32_read(uint16_t mem_addr, uint8_t *buf, uint16_t len);
/* len must not cross a 32-byte page boundary. Waits for the internal write cycle. */
HAL_StatusTypeDef at24c32_write(uint16_t mem_addr, const uint8_t *buf, uint16_t len);
/* Writes a test pattern to the last page and reads it back. */
void              at24c32_selftest(void);
void              at24c32_printInfo(void);

#endif
