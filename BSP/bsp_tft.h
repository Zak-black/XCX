/**
  ******************************************************************************
  * @file    bsp_tft.h
  * @brief   Board TFT port: initialisation and simple UI helpers
  ******************************************************************************
  */
#ifndef __BSP_TFT_H
#define __BSP_TFT_H

#include "main.h"
#include "st7735.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BSP_TFT_HEADER_H 16
#define BSP_TFT_FOOTER_H 14
#define BSP_TFT_CONTENT_Y BSP_TFT_HEADER_H

void bsp_tft_init(void);

void bsp_tft_clear(uint16_t color);
void bsp_tft_header(const char *title);
void bsp_tft_footer(const char *hint);
void bsp_tft_content_clear(void);
void bsp_tft_splash(void);

#ifdef __cplusplus
}
#endif
#endif /* __BSP_TFT_H */
