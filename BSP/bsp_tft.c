/**
  ******************************************************************************
  * @file    bsp_tft.c
  * @brief   TFT board port and UI helpers
  ******************************************************************************
  */

#include "bsp_tft.h"
#include <string.h>

#define HEADER_BG ST7735_NAVY
#define FOOTER_BG ST7735_DGRAY
#define CONTENT_BG ST7735_BLACK

void bsp_tft_init(void)
{
  st7735_init();
  st7735_set_rotation(ST7735_ROT_90);
  st7735_fill(ST7735_BLACK);
}

void bsp_tft_clear(uint16_t color)
{
  st7735_fill(color);
}

void bsp_tft_header(const char *title)
{
  st7735_fill_rect(0, 0, ST7735_WIDTH, BSP_TFT_HEADER_H, HEADER_BG);
  st7735_draw_string(4, 0, title, ST7735_WHITE, HEADER_BG, 16);
}

void bsp_tft_footer(const char *hint)
{
  st7735_fill_rect(0, ST7735_HEIGHT - BSP_TFT_FOOTER_H,
                   ST7735_WIDTH, BSP_TFT_FOOTER_H, FOOTER_BG);
  st7735_draw_string(2, ST7735_HEIGHT - BSP_TFT_FOOTER_H + 1, hint,
                     ST7735_CYAN, FOOTER_BG, 12);
}

void bsp_tft_content_clear(void)
{
  st7735_fill_rect(0, BSP_TFT_CONTENT_Y, ST7735_WIDTH,
                   ST7735_HEIGHT - BSP_TFT_CONTENT_Y - BSP_TFT_FOOTER_H,
                   CONTENT_BG);
}

void bsp_tft_splash(void)
{
  st7735_fill(ST7735_BLACK);
  st7735_fill_rect(0, 0, ST7735_WIDTH, 28, ST7735_NAVY);
  st7735_draw_string(6, 6, "SAST 2026", ST7735_WHITE, ST7735_NAVY, 16);

  st7735_draw_string(8, 44, "STM32F411CEU6", ST7735_CYAN, ST7735_BLACK, 16);
  st7735_draw_string(8, 64, "ST7735S 128x160", ST7735_YELLOW, ST7735_BLACK, 12);
  st7735_draw_string(8, 80, "BSP / App Demo", ST7735_GRAY, ST7735_BLACK, 12);

  st7735_draw_rect(4, 36, 120, 62, ST7735_DGRAY);
  st7735_draw_string(8, 104, "K1/* : NEXT", ST7735_WHITE, ST7735_BLACK, 12);
  st7735_draw_string(8, 120, "K2/# : PREV", ST7735_WHITE, ST7735_BLACK, 12);
  st7735_draw_string(8, 136, "UART: TASK n", ST7735_GREEN, ST7735_BLACK, 12);
}
