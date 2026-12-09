/**
  ******************************************************************************
  * @file    st7735.c
  * @brief   ST7735S 128x160 SPI TFT driver
  ******************************************************************************
  */

#include "st7735.h"
#include "st7735_font.h"
#include "spi.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* Panel RAM offsets (0 for the 128x160 module used on the SAST board) */
#define ST7735_X_OFFSET 0U
#define ST7735_Y_OFFSET 0U

static SPI_HandleTypeDef *s_spi;
static uint16_t s_w = 128U;
static uint16_t s_h = 160U;
static uint8_t  s_rot = ST7735_ROT_90;

#define ST7735_MAX_WIDTH 160U
static uint8_t s_line[ST7735_MAX_WIDTH * 2U];

#define TFT_DC_LOW()   (TFT_DC_GPIO_Port->BSRR = (uint32_t)TFT_DC_Pin << 16U)
#define TFT_DC_HIGH()  (TFT_DC_GPIO_Port->BSRR = (uint32_t)TFT_DC_Pin)
#define TFT_RST_LOW()  (TFT_RES_GPIO_Port->BSRR = (uint32_t)TFT_RES_Pin << 16U)
#define TFT_RST_HIGH() (TFT_RES_GPIO_Port->BSRR = (uint32_t)TFT_RES_Pin)

static void tft_spi_write(const uint8_t *data, uint16_t len)
{
  if ((data == NULL) || (len == 0U)) {
    return;
  }
  (void)HAL_SPI_Transmit(s_spi, (uint8_t *)data, len, 1000U);
}

static void tft_write_cmd(uint8_t cmd)
{
  TFT_DC_LOW();
  tft_spi_write(&cmd, 1U);
}

static void tft_write_data(const uint8_t *data, uint16_t len)
{
  TFT_DC_HIGH();
  tft_spi_write(data, len);
}

static void tft_write_data8(uint8_t data)
{
  tft_write_data(&data, 1U);
}

static void tft_hw_reset(void)
{
  TFT_RST_HIGH();
  HAL_Delay(5);
  TFT_RST_LOW();
  HAL_Delay(20);
  TFT_RST_HIGH();
  HAL_Delay(120);
}

static void tft_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
  uint8_t buf[4];

  x0 += ST7735_X_OFFSET;
  x1 += ST7735_X_OFFSET;
  y0 += ST7735_Y_OFFSET;
  y1 += ST7735_Y_OFFSET;

  tft_write_cmd(0x2A); /* column address set */
  buf[0] = (uint8_t)(x0 >> 8);
  buf[1] = (uint8_t)x0;
  buf[2] = (uint8_t)(x1 >> 8);
  buf[3] = (uint8_t)x1;
  tft_write_data(buf, 4U);

  tft_write_cmd(0x2B); /* row address set */
  buf[0] = (uint8_t)(y0 >> 8);
  buf[1] = (uint8_t)y0;
  buf[2] = (uint8_t)(y1 >> 8);
  buf[3] = (uint8_t)y1;
  tft_write_data(buf, 4U);

  tft_write_cmd(0x2C); /* memory write */
}

void st7735_init(void)
{
  s_spi = &hspi1;
  s_rot = ST7735_ROT_90;
  s_w = 128U;
  s_h = 160U;

  tft_hw_reset();

  tft_write_cmd(0x01); /* software reset */
  HAL_Delay(120);

  tft_write_cmd(0x11); /* sleep out */
  HAL_Delay(120);

  /* frame rate */
  tft_write_cmd(0xB1);
  tft_write_data8(0x05); tft_write_data8(0x3C); tft_write_data8(0x3C);
  tft_write_cmd(0xB2);
  tft_write_data8(0x05); tft_write_data8(0x3C); tft_write_data8(0x3C);
  tft_write_cmd(0xB3);
  tft_write_data8(0x05); tft_write_data8(0x3C); tft_write_data8(0x3C);
  tft_write_data8(0x05); tft_write_data8(0x3C); tft_write_data8(0x3C);

  tft_write_cmd(0xB4); /* dot inversion */
  tft_write_data8(0x03);

  /* power sequence */
  tft_write_cmd(0xC0);
  tft_write_data8(0x28); tft_write_data8(0x08); tft_write_data8(0x04);
  tft_write_cmd(0xC1);
  tft_write_data8(0xC0);
  tft_write_cmd(0xC2);
  tft_write_data8(0x0D); tft_write_data8(0x00);
  tft_write_cmd(0xC3);
  tft_write_data8(0x8D); tft_write_data8(0x2A);
  tft_write_cmd(0xC4);
  tft_write_data8(0x8D); tft_write_data8(0xEE);
  tft_write_cmd(0xC5); /* VCOM */
  tft_write_data8(0x1A);

  st7735_set_rotation(ST7735_ROT_90);

  /* gamma */
  tft_write_cmd(0xE0);
  {
    static const uint8_t gp[16] = {0x04, 0x22, 0x07, 0x0A, 0x2E, 0x30, 0x25, 0x2A,
                                   0x28, 0x26, 0x2E, 0x3A, 0x00, 0x01, 0x03, 0x13};
    tft_write_data(gp, 16U);
  }
  tft_write_cmd(0xE1);
  {
    static const uint8_t gn[16] = {0x04, 0x16, 0x06, 0x0D, 0x2D, 0x26, 0x23, 0x27,
                                   0x27, 0x25, 0x2D, 0x3B, 0x00, 0x01, 0x04, 0x13};
    tft_write_data(gn, 16U);
  }

  tft_write_cmd(0x3A); /* 16 bit/pixel */
  tft_write_data8(0x05);
  tft_write_cmd(0x29); /* display on */
  HAL_Delay(20);

  st7735_fill(ST7735_BLACK);
}

void st7735_set_rotation(uint8_t rot)
{
  uint8_t madctl;
  s_rot = rot;

  switch (rot) {
    case ST7735_ROT_0:   madctl = 0x00U; s_w = 128U; s_h = 160U; break;
    case ST7735_ROT_90:  madctl = 0xC0U; s_w = 128U; s_h = 160U; break;
    case ST7735_ROT_180: madctl = 0x70U; s_w = 160U; s_h = 128U; break;
    default:             madctl = 0xA0U; s_w = 160U; s_h = 128U; break;
  }

  tft_write_cmd(0x36);
  tft_write_data8(madctl);
}

uint16_t st7735_width(void)  { return s_w; }
uint16_t st7735_height(void) { return s_h; }

void st7735_fill(uint16_t color)
{
  st7735_fill_rect(0, 0, (int16_t)s_w, (int16_t)s_h, color);
}

void st7735_fill_rect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color)
{
  int16_t x0 = x, y0 = y;
  int16_t x1, y1;
  uint16_t bytes;
  uint16_t i;

  if ((w <= 0) || (h <= 0)) {
    return;
  }
  if ((x0 >= (int16_t)s_w) || (y0 >= (int16_t)s_h)) {
    return;
  }
  if (x0 < 0) { w += x0; x0 = 0; }
  if (y0 < 0) { h += y0; y0 = 0; }
  if ((x0 + w) > (int16_t)s_w) { w = (int16_t)s_w - x0; }
  if ((y0 + h) > (int16_t)s_h) { h = (int16_t)s_h - y0; }
  if ((w <= 0) || (h <= 0)) {
    return;
  }

  x1 = (int16_t)(x0 + w - 1);
  y1 = (int16_t)(y0 + h - 1);
  tft_set_window((uint16_t)x0, (uint16_t)y0, (uint16_t)x1, (uint16_t)y1);

  bytes = (uint16_t)w * 2U;
  for (i = 0U; i < bytes; i += 2U) {
    s_line[i]      = (uint8_t)(color >> 8);
    s_line[i + 1U] = (uint8_t)color;
  }

  TFT_DC_HIGH();
  for (i = 0U; i < (uint16_t)h; i++) {
    tft_spi_write(s_line, bytes);
  }
}

void st7735_draw_pixel(int16_t x, int16_t y, uint16_t color)
{
  uint8_t buf[2];

  if ((x < 0) || (y < 0) || (x >= (int16_t)s_w) || (y >= (int16_t)s_h)) {
    return;
  }
  tft_set_window((uint16_t)x, (uint16_t)y, (uint16_t)x, (uint16_t)y);
  buf[0] = (uint8_t)(color >> 8);
  buf[1] = (uint8_t)color;
  tft_write_data(buf, 2U);
}

void st7735_draw_hline(int16_t x, int16_t y, int16_t w, uint16_t color)
{
  st7735_fill_rect(x, y, w, 1, color);
}

void st7735_draw_vline(int16_t x, int16_t y, int16_t h, uint16_t color)
{
  st7735_fill_rect(x, y, 1, h, color);
}

void st7735_draw_rect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color)
{
  st7735_draw_hline(x, y, w, color);
  st7735_draw_hline(x, (int16_t)(y + h - 1), w, color);
  st7735_draw_vline(x, y, h, color);
  st7735_draw_vline((int16_t)(x + w - 1), y, h, color);
}

void st7735_draw_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color)
{
  int16_t dx = (int16_t)((x1 > x0) ? (x1 - x0) : (x0 - x1));
  int16_t dy = (int16_t)((y1 > y0) ? (y1 - y0) : (y0 - y1));
  int16_t sx = (x0 < x1) ? 1 : -1;
  int16_t sy = (y0 < y1) ? 1 : -1;
  int16_t err = (int16_t)(dx - dy);

  for (;;) {
    st7735_draw_pixel(x0, y0, color);
    if ((x0 == x1) && (y0 == y1)) {
      break;
    }
    {
      int16_t e2 = (int16_t)(2 * err);
      if (e2 > -dy) { err = (int16_t)(err - dy); x0 = (int16_t)(x0 + sx); }
      if (e2 < dx)  { err = (int16_t)(err + dx); y0 = (int16_t)(y0 + sy); }
    }
  }
}

void st7735_draw_circle(int16_t x0, int16_t y0, int16_t r, uint16_t color)
{
  int16_t f = (int16_t)(1 - r);
  int16_t ddF_x = 1;
  int16_t ddF_y = (int16_t)(-2 * r);
  int16_t x = 0;
  int16_t y = r;

  st7735_draw_pixel(x0, (int16_t)(y0 + r), color);
  st7735_draw_pixel(x0, (int16_t)(y0 - r), color);
  st7735_draw_pixel((int16_t)(x0 + r), y0, color);
  st7735_draw_pixel((int16_t)(x0 - r), y0, color);

  while (x < y) {
    if (f >= 0) { y--; ddF_y = (int16_t)(ddF_y + 2); f = (int16_t)(f + ddF_y); }
    x++;
    ddF_x = (int16_t)(ddF_x + 2);
    f = (int16_t)(f + ddF_x);
    st7735_draw_pixel((int16_t)(x0 + x), (int16_t)(y0 + y), color);
    st7735_draw_pixel((int16_t)(x0 - x), (int16_t)(y0 + y), color);
    st7735_draw_pixel((int16_t)(x0 + x), (int16_t)(y0 - y), color);
    st7735_draw_pixel((int16_t)(x0 - x), (int16_t)(y0 - y), color);
    st7735_draw_pixel((int16_t)(x0 + y), (int16_t)(y0 + x), color);
    st7735_draw_pixel((int16_t)(x0 - y), (int16_t)(y0 + x), color);
    st7735_draw_pixel((int16_t)(x0 + y), (int16_t)(y0 - x), color);
    st7735_draw_pixel((int16_t)(x0 - y), (int16_t)(y0 - x), color);
  }
}

void st7735_fill_circle(int16_t x0, int16_t y0, int16_t r, uint16_t color)
{
  int16_t x = r;
  int16_t y = 0;
  int16_t err = 0;

  while (x >= y) {
    st7735_draw_hline((int16_t)(x0 - x), (int16_t)(y0 + y), (int16_t)(2 * x + 1), color);
    st7735_draw_hline((int16_t)(x0 - x), (int16_t)(y0 - y), (int16_t)(2 * x + 1), color);
    st7735_draw_hline((int16_t)(x0 - y), (int16_t)(y0 + x), (int16_t)(2 * y + 1), color);
    st7735_draw_hline((int16_t)(x0 - y), (int16_t)(y0 - x), (int16_t)(2 * y + 1), color);
    y++;
    err = (int16_t)(err + (2 * y + 1));
    if (err > 0) {
      x--;
      err = (int16_t)(err - (2 * x + 1));
    }
  }
}

void st7735_draw_image(int16_t x, int16_t y, int16_t w, int16_t h, const uint16_t *pixels)
{
  int16_t row;
  int16_t col;

  if ((pixels == NULL) || (w <= 0) || (h <= 0) || (x < 0) || (y < 0) ||
      ((x + w) > (int16_t)s_w) || ((y + h) > (int16_t)s_h)) {
    return;
  }

  tft_set_window((uint16_t)x, (uint16_t)y, (uint16_t)(x + w - 1), (uint16_t)(y + h - 1));
  TFT_DC_HIGH();
  for (row = 0; row < h; row++) {
    for (col = 0; col < w; col++) {
      uint16_t c = pixels[(uint32_t)row * (uint32_t)w + (uint32_t)col];
      s_line[(uint16_t)col * 2U] = (uint8_t)(c >> 8);
      s_line[(uint16_t)col * 2U + 1U] = (uint8_t)c;
    }
    tft_spi_write(s_line, (uint16_t)w * 2U);
  }
}

static const uint8_t *tft_font(uint8_t size)
{
  switch (size) {
    case 12: return (const uint8_t *)ascii_1206;
    case 16: return (const uint8_t *)ascii_1608;
    case 24: return (const uint8_t *)ascii_2412;
    default: return NULL;
  }
}

static uint8_t tft_font_w(uint8_t size)
{
  switch (size) {
    case 12: return 6U;
    case 16: return 8U;
    case 24: return 12U;
    default: return 0U;
  }
}

static uint16_t tft_bitmap_index(uint8_t size, char c)
{
  return (uint16_t)((uint16_t)(uint8_t)c - 32U) * (uint16_t)((size == 12U) ? 12U : ((size == 16U) ? 16U : 48U));
}

void st7735_draw_char(int16_t x, int16_t y, char c, uint16_t fg, uint16_t bg, uint8_t size)
{
  const uint8_t *font = tft_font(size);
  uint8_t fw = tft_font_w(size);
  uint8_t bytes_per_row;
  uint16_t base;
  uint8_t row;
  uint8_t b;

  if ((font == NULL) || (fw == 0U)) {
    return;
  }
  if ((c < 32) || (c > 126)) {
    c = '?';
  }
  if ((x < 0) || (y < 0) || ((x + (int16_t)fw) > (int16_t)s_w) || ((y + (int16_t)size) > (int16_t)s_h)) {
    return;
  }

  bytes_per_row = (uint8_t)((fw + 7U) / 8U);
  base = tft_bitmap_index(size, c);

  tft_set_window((uint16_t)x, (uint16_t)y,
                 (uint16_t)(x + fw - 1), (uint16_t)(y + size - 1));

  TFT_DC_HIGH();
  for (row = 0U; row < size; row++) {
    uint8_t px = 0U;
    for (b = 0U; b < bytes_per_row; b++) {
      uint8_t bits = font[base + (uint16_t)row * bytes_per_row + b];
      uint8_t bit;
      for (bit = 0U; bit < 8U; bit++) {
        uint16_t color = ((bits & (1U << bit)) != 0U) ? fg : bg;
        s_line[px * 2U] = (uint8_t)(color >> 8);
        s_line[px * 2U + 1U] = (uint8_t)color;
        px++;
      }
    }
    tft_spi_write(s_line, (uint16_t)fw * 2U);
  }
}

void st7735_draw_string(int16_t x, int16_t y, const char *s, uint16_t fg, uint16_t bg, uint8_t size)
{
  uint8_t fw = tft_font_w(size);

  if ((s == NULL) || (fw == 0U)) {
    return;
  }
  while (*s != '\0') {
    if ((x >= (int16_t)s_w) || (y >= (int16_t)s_h)) {
      break;
    }
    st7735_draw_char(x, y, *s, fg, bg, size);
    x = (int16_t)(x + fw);
    s++;
  }
}

void st7735_printf(int16_t x, int16_t y, uint16_t fg, uint16_t bg, uint8_t size, const char *fmt, ...)
{
  char buf[96];
  va_list ap;

  va_start(ap, fmt);
  (void)vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  st7735_draw_string(x, y, buf, fg, bg, size);
}
