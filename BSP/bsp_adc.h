/**
  ******************************************************************************
  * @file    bsp_adc.h
  * @brief   ADC1_IN4 (PA4) with TIM3_TRGO trigger + DMA
  ******************************************************************************
  */
#ifndef __BSP_ADC_H
#define __BSP_ADC_H

#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BSP_ADC_LEN 512U
#define BSP_ADC_VREF_MV 3300U

void bsp_adc_init(void);

/* Start one 512 sample block at the requested trigger rate (1k..50k). */
uint8_t bsp_adc_start(uint32_t sample_rate_hz);
void bsp_adc_stop(void);
uint8_t bsp_adc_ready(void);

/* Statistics of the last completed block, in millivolts. */
void bsp_adc_stats(uint16_t *min_mv, uint16_t *max_mv, uint16_t *mean_mv, uint16_t *rms_mv);
const uint16_t *bsp_adc_buffer(void);
uint16_t bsp_adc_raw_to_mv(uint16_t raw);
uint32_t bsp_adc_rate(void);

#ifdef __cplusplus
}
#endif
#endif /* __BSP_ADC_H */
