/**
  ******************************************************************************
  * @file    bsp_timer.h
  * @brief   TIM3 PWM signal generator + TIM4 input capture
  *
  *  TIM3_CH1 (PB4) -> 4th order RC low pass -> ADC1_IN4 (PA4)
  *  TIM3_CH2 (PB5) -> external PWM output (jumper PB5 -> PB8 to measure it)
  *  TIM4_CH3 (PB8) -> input capture (HC-SR04 ECHO or external signal)
  ******************************************************************************
  */
#ifndef __BSP_TIMER_H
#define __BSP_TIMER_H

#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

void bsp_timer_init(void);

/* TIM3_CH2 : 15 Hz .. 100 kHz, duty in per-mille (0..1000) */
void bsp_timer_pwm(uint32_t freq_hz, uint16_t duty_permille);
void bsp_timer_pwm_off(void);

/* TIM3_CH1 test signal (the RC filter turns it into an analog voltage) */
void bsp_timer_sig_dc(uint16_t duty_permille);
void bsp_timer_sig_square(uint32_t tone_hz);
void bsp_timer_sig_off(void);
uint32_t bsp_timer_carrier(void);

/* Set the PWM carrier / ADC trigger rate (1 kHz .. 50 kHz). */
void bsp_timer_set_carrier(uint32_t freq_hz);

/* TIM4_CH3 input capture: frequency + duty of an external signal */
void bsp_timer_ic_start(void);
void bsp_timer_ic_stop(void);
uint8_t bsp_timer_ic_read(uint32_t *freq_hz, uint16_t *duty_permille);

/* HC-SR04 support (ECHO on PB8) */
void bsp_timer_echo_mode(uint8_t on);
uint8_t bsp_timer_echo_width(uint32_t *width_us);
uint32_t bsp_timer_echo_last_us(void);

#ifdef __cplusplus
}
#endif
#endif /* __BSP_TIMER_H */
