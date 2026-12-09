/**
  ******************************************************************************
  * @file    bsp_sonar.h
  * @brief   Distance sensors: HC-SR04 (PB9/PB8) and I2C ultrasonic modules
  ******************************************************************************
  */
#ifndef __BSP_SONAR_H
#define __BSP_SONAR_H

#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
  SONAR_SRC_NONE = 0,
  SONAR_SRC_HCSR04,    /* TRIG = PB9, ECHO = PB8 (TIM4_CH3) */
  SONAR_SRC_SRF02,     /* I2C 0x70, SRF02 compatible: 0x51 cm command */
  SONAR_SRC_RCWL1601   /* I2C 0x57, 2-byte distance */
} sonar_src_t;

void bsp_sonar_init(void);

/* Probes the I2C bus and chooses a sensor source. */
sonar_src_t bsp_sonar_detect(void);
sonar_src_t bsp_sonar_source(void);
uint8_t bsp_sonar_set_source(sonar_src_t src);

/* Returns 1 and the distance in millimetres on success. */
uint8_t bsp_sonar_read_mm(uint16_t *mm);
const char *bsp_sonar_name(sonar_src_t src);

#ifdef __cplusplus
}
#endif
#endif /* __BSP_SONAR_H */
