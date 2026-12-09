/**
  ******************************************************************************
  * @file    st7735.h
  * @brief   ST7735S 128x160 SPI TFT driver (board specific port layer)
  *
  * Hardware (2026SAST 学习板):
  *   SCL  -> PA5  (SPI1_SCK)
  *   SDA  -> PA7  (SPI1_MOSI)
  *   RES  -> PA6  (GPIO)
  *   DC   -> PB0  (GPIO)
  *   CS   -> GND on board (always selected, no MCU pin)
  *   BL   -> not connected (backlight always on)
  *
  * ASCII fonts (6x12 / 8x16 / 12x24) are taken from the SAST club ST7735
  * library (author zzy, 2025-07-12) and kept in st7735_font.h.
  ******************************************************************************
  */
#ifndef __ST7735_H
#define __ST7735_H

#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ST7735_WIDTH  128U
#define ST7735_HEIGHT 160U

#define ST7735_ROT_0    0U   /* portrait  128x160 */
#define ST7735_ROT_90   1U   /* portrait  mirrored 128x160 (default) */
#define ST7735_ROT_180  2U   /* landscape 160x128 */
#define ST7735_ROT_270  3U   /* landscape 160x128 mirrored */

/* RGB565 helper */
#define ST7735_RGB565(r, g, b) ((uint16_t)((((r) & 0xF8U) << 8) | (((g) & 0xFCU) << 3) | (((b) & 0xF8U) >> 3)))

#define ST7735_BLACK   0x0000U
#define ST7735_WHITE   0xFFFFU
#define ST7735_RED     0xF800U
#define ST7735_GREEN   0x07E0U
#define ST7735_BLUE    0x001FU
#define ST7735_YELLOW  0xFFE0U
#define ST7735_CYAN    0x07FFU
#define ST7735_MAGENTA 0xF81FU
#define ST7735_ORANGE  0xFD20U
#define ST7735_GRAY    0x8410U
#define ST7735_DGRAY   0x4208U
#define ST7735_NAVY    0x000FU
#define ST7735_TEAL    0x0410U

void st7735_init(void);
void st7735_set_rotation(uint8_t rot);
uint16_t st7735_width(void);
uint16_t st7735_height(void);

void st7735_fill(uint16_t color);
void st7735_fill_rect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
void st7735_draw_pixel(int16_t x, int16_t y, uint16_t color);
void st7735_draw_hline(int16_t x, int16_t y, int16_t w, uint16_t color);
void st7735_draw_vline(int16_t x, int16_t y, int16_t h, uint16_t color);
void st7735_draw_rect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
void st7735_draw_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color);
void st7735_draw_circle(int16_t x0, int16_t y0, int16_t r, uint16_t color);
void st7735_fill_circle(int16_t x0, int16_t y0, int16_t r, uint16_t color);

/* RGB565 image, row major, w*h pixels */
void st7735_draw_image(int16_t x, int16_t y, int16_t w, int16_t h, const uint16_t *pixels);

/* size: 12 (6x12), 16 (8x16), 24 (12x24) */
void st7735_draw_char(int16_t x, int16_t y, char c, uint16_t fg, uint16_t bg, uint8_t size);
void st7735_draw_string(int16_t x, int16_t y, const char *s, uint16_t fg, uint16_t bg, uint8_t size);
void st7735_printf(int16_t x, int16_t y, uint16_t fg, uint16_t bg, uint8_t size, const char *fmt, ...);

#ifdef __cplusplus
}
#endif
#endif /* __ST7735_H */
