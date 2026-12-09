/**
  ******************************************************************************
  * @file    bsp_led.h
  * @brief   On-board LEDs and RGB LED (TIM2 PWM)
  ******************************************************************************
  */
#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BSP_LED1 0U
#define BSP_LED2 1U

void bsp_led_init(void);

/* LED1 (PC14) / LED2 (PC15), active high */
void bsp_led_set(uint8_t led, uint8_t on);
void bsp_led_toggle(uint8_t led);

/* RGB LED (PA0/PA1/PA2), 0..255 per channel, common cathode */
void bsp_rgb_write(uint8_t r, uint8_t g, uint8_t b);
void bsp_rgb_off(void);
uint16_t bsp_rgb_get_r(void);
uint16_t bsp_rgb_get_g(void);
uint16_t bsp_rgb_get_b(void);

#ifdef __cplusplus
}
#endif
#endif /* __BSP_LED_H */
