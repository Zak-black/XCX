/**
  ******************************************************************************
  * @file    bsp_system.h
  * @brief   System clock (HSI -> PLL 96 MHz), time base and delay helpers
  ******************************************************************************
  */
#ifndef __BSP_SYSTEM_H
#define __BSP_SYSTEM_H

#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Reconfigure SYSCLK to 96 MHz (HSI/8 * 192 / 4). Called from USER CODE SysInit. */
void bsp_system_clock_init(void);
void bsp_system_init(void);

uint32_t bsp_millis(void);
uint32_t bsp_micros(void);
void bsp_delay_us(uint32_t us);
void bsp_delay_ms(uint32_t ms);

#ifdef __cplusplus
}
#endif
#endif /* __BSP_SYSTEM_H */
