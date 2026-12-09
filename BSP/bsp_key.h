/**
  ******************************************************************************
  * @file    bsp_key.h
  * @brief   4x4 matrix keypad + 2 user keys with debouncing and an event queue
  ******************************************************************************
  */
#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BSP_KEY_MATRIX_NUM 16U
#define BSP_KEY_K1         16U
#define BSP_KEY_K2         17U
#define BSP_KEY_NUM        18U

typedef struct {
  uint8_t  code;     /* 0..15 matrix, 16 = KEY1, 17 = KEY2 */
  uint8_t  pressed;  /* 1 = pressed, 0 = released */
  uint32_t time_ms;  /* scan time of the event */
} bsp_key_event_t;

void bsp_key_init(void);

/* Call every 5 ms (the scan is non-blocking). */
void bsp_key_scan(uint32_t now_ms);

/* Pop one event from the queue. Returns 1 when an event was available. */
uint8_t bsp_key_pop(bsp_key_event_t *ev);

/* Current debounced state, bit N = key N. */
uint32_t bsp_key_state(void);
uint8_t bsp_key_down(uint8_t code);

/* 1 = KEY1/KEY2 active low (idle high), 0 = active high (idle low) */
uint8_t bsp_key_active_low(void);

/* Character printed on the key cap: '1'..'9', 'A'..'D', '*', '0', '#'. */
char bsp_key_char(uint8_t code);

#ifdef __cplusplus
}
#endif
#endif /* __BSP_KEY_H */
