#ifndef ST7735_H
#define ST7735_H

#include "main.h"

/* 1.8" 128x160 TFT module with the ST7735 (ST7735R / ST7735S) controller, 4-line SPI, RGB565.
   ST7735 datasheet V2.1 (Sitronix):
   https://www.displayfuture.com/Display/datasheet/controller/ST7735.pdf
   Used from the datasheet: 4-line serial interface (chapter 9.3: D/CX low = command, SDA sampled on
   the rising edge of SCL, MSB first; chapter 8.3: write cycle >= 66 ns), reset timing (chapter 9.16:
   reset pulse >= 10 us, 5 ms after RESX high, 120 ms after SLPOUT), commands
   SWRESET/SLPOUT/COLMOD/MADCTL/CASET/RASET/RAMWR/DISPON (chapter 10).

   The display is write-only, so it uses software (bit-banged) SPI on free Arduino analog pins.
   Hardware SPI1 (D13/D12/D11) is not used, because the encoder sits on those pins.

     Display pin   STM32 pin   Arduino
     SCL (SCK)     PC5         A0
     SDA (MOSI)    PC4         A1
     A0 / DC       PC3         A2
     RESET (RST)   PC2         A3
     CS            PC1         A4
     VCC, LED/BL   3V3
     GND           GND                                                                         */

#define ST7735_SCK_PORT   GPIOC
#define ST7735_SCK_PIN    GPIO_PIN_5
#define ST7735_SDA_PORT   GPIOC
#define ST7735_SDA_PIN    GPIO_PIN_4
#define ST7735_DC_PORT    GPIOC
#define ST7735_DC_PIN     GPIO_PIN_3
#define ST7735_RST_PORT   GPIOC
#define ST7735_RST_PIN    GPIO_PIN_2
#define ST7735_CS_PORT    GPIOC
#define ST7735_CS_PIN     GPIO_PIN_1

#define ST7735_WIDTH      128u
#define ST7735_HEIGHT     160u

/* Module variants differ (the colored tab on the protective film):
   - Black / red tab : offsets 0, 0
   - Green tab       : ST7735_COL_OFFSET 2, ST7735_ROW_OFFSET 1
   MADCTL (datasheet 10.1.26): MY=0x80, MX=0x40, MV=0x20, ML=0x10, RGB=0x08 (1 = BGR filter).
   0xC0 = portrait, RGB order. If red and blue are swapped on your module, use 0xC8. */
#define ST7735_COL_OFFSET 0u
#define ST7735_ROW_OFFSET 0u
#define ST7735_MADCTL     0xC0u

/* RGB565 colors */
#define ST7735_BLACK      0x0000u
#define ST7735_WHITE      0xFFFFu
#define ST7735_RED        0xF800u
#define ST7735_GREEN      0x07E0u
#define ST7735_BLUE       0x001Fu
#define ST7735_YELLOW     0xFFE0u
#define ST7735_CYAN       0x07FFu

void st7735_init(void);                       /* reset, init sequence, shows a "DoseSense" test screen */
void st7735_fillScreen(uint16_t color);
void st7735_fillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
/* 5x7 font, each character cell is 6x8 pixels * scale. '\n' starts a new line. Returns next x. */
uint16_t st7735_drawString(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg, uint8_t scale);
void st7735_printInfo(void);                  /* prints state to the UART and updates the uptime line on the screen */

#endif
