/**
  ******************************************************************************
  * @file    bsp_buzzer.h
  * @brief   Buzzer driver (TIM9_CH2 PWM on PA3, NPN driver)
  ******************************************************************************
  */
#ifndef __BSP_BUZZER_H
#define __BSP_BUZZER_H

#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

void bsp_buzzer_init(void);

/* freq_hz: 0 => off; duty_percent: 0..100 (50 is the loudest for a passive buzzer) */
void bsp_buzzer_tone(uint16_t freq_hz, uint8_t duty_percent);
void bsp_buzzer_off(void);
uint16_t bsp_buzzer_get_freq(void);

/* 1 = Do, 2 = Re, ... 7 = Si (C5..B5) */
void bsp_buzzer_note(uint8_t note);

#ifdef __cplusplus
}
#endif
#endif /* __BSP_BUZZER_H */
