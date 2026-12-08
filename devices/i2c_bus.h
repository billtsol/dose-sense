#ifndef I2C_BUS_H
#define I2C_BUS_H

#include "main.h"

/* STM32L4+ reference manual RM0432, chapter "Inter-integrated circuit (I2C) interface"
   https://www.st.com/resource/en/reference_manual/rm0432-stm32l4-series-advanced-armbased-32bit-mcus-stmicroelectronics.pdf
   HAL API: UM2214 "Description of STM32L4/L4+ HAL and low-layer drivers". */

/* I2C1 on Arduino D15 (PB8 = SCL) / D14 (PB9 = SDA), configured by CubeMX in main.c. */
extern I2C_HandleTypeDef hi2c1;

#define I2C_TIMEOUT_MS   20u

/* 7-bit addresses. HAL functions expect them shifted left by 1. */
#define I2C_ADDR_MCP23017  0x20u   /* MCP23017 datasheet, Fig. 3-6: 0100 A2 A1 A0, A2..A0 = GND */
#define I2C_ADDR_SH1106    0x3Cu   /* SH1106 datasheet, "I2C-bus interface": 011110 SA0, SA0 = 0 */
#define I2C_ADDR_AT24C32   0x57u   /* AT24C32 datasheet, "Device Addressing": 1010 A2 A1 A0, module jumpers open = 111 */
#define I2C_ADDR_DS3231    0x68u   /* DS3231 datasheet, "I2C Serial Data Bus": slave address 1101000 */

void i2c_bus_scan(void);
void i2c_bus_printInfo(void);

#endif
