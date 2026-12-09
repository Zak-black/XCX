/**
  ******************************************************************************
  * @file    bsp_adc.c
  * @brief   ADC1_IN4 acquisition (TIM3 update trigger + DMA2 Stream0)
  *
  *  PA4 is fed by the on-board 4th order low-pass filter, whose input is
  *  TIM3_CH1 (PB4).  The ADC is triggered by TIM3 TRGO, so the sample rate is
  *  exactly the TIM3 update rate and can be changed at run time.
  ******************************************************************************
  */

#include "bsp_adc.h"
#include "adc.h"

extern DMA_HandleTypeDef hdma_adc1;
#include "bsp_timer.h"
#include <string.h>

static uint16_t s_buf[BSP_ADC_LEN];
static volatile uint8_t s_ready;
static uint32_t s_rate = 10000U;

static uint32_t isqrt32(uint32_t x)
{
  uint32_t r = 0U;
  uint32_t bit = 1UL << 30;

  while (bit > x) {
    bit >>= 2;
  }
  while (bit != 0U) {
    if (x >= (r + bit)) {
      x -= (r + bit);
      r = (r >> 1) + bit;
    } else {
      r >>= 1;
    }
    bit >>= 2;
  }
  return r;
}

void bsp_adc_init(void)
{
  s_ready = 0U;
  memset(s_buf, 0, sizeof(s_buf));

  /* single block per start */
  hdma_adc1.Init.Mode = DMA_NORMAL;
  (void)HAL_DMA_Init(&hdma_adc1);

  s_rate = 10000U;
}

uint8_t bsp_adc_start(uint32_t sample_rate_hz)
{
  if ((sample_rate_hz < 1000U) || (sample_rate_hz > 50000U)) {
    return 0U;
  }
  (void)HAL_ADC_Stop_DMA(&hadc1);
  __HAL_ADC_CLEAR_FLAG(&hadc1, ADC_FLAG_OVR | ADC_FLAG_EOC | ADC_FLAG_STRT);
  s_ready = 0U;
  s_rate = sample_rate_hz;
  bsp_timer_set_carrier(sample_rate_hz);

  if (HAL_ADC_Start_DMA(&hadc1, (uint32_t *)s_buf, BSP_ADC_LEN) != HAL_OK) {
    return 0U;
  }
  return 1U;
}

void bsp_adc_stop(void)
{
  (void)HAL_ADC_Stop_DMA(&hadc1);
  s_ready = 0U;
}

uint8_t bsp_adc_ready(void)
{
  return s_ready;
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
  if (hadc->Instance == ADC1) {
    s_ready = 1U;
  }
}

const uint16_t *bsp_adc_buffer(void)
{
  return s_buf;
}

uint16_t bsp_adc_raw_to_mv(uint16_t raw)
{
  return (uint16_t)(((uint32_t)raw * BSP_ADC_VREF_MV) / 4095U);
}

uint32_t bsp_adc_rate(void)
{
  return s_rate;
}

void bsp_adc_stats(uint16_t *min_mv, uint16_t *max_mv, uint16_t *mean_mv, uint16_t *rms_mv)
{
  uint32_t sum = 0U;
  uint64_t sumsq = 0U;
  uint16_t vmin = 4095U;
  uint16_t vmax = 0U;
  uint32_t mean;
  uint32_t ms;
  uint16_t i;

  for (i = 0U; i < BSP_ADC_LEN; i++) {
    uint32_t v = s_buf[i];
    sum += v;
    sumsq += (uint64_t)v * v;
    if (s_buf[i] < vmin) { vmin = s_buf[i]; }
    if (s_buf[i] > vmax) { vmax = s_buf[i]; }
  }
  mean = sum / BSP_ADC_LEN;
  ms = isqrt32((uint32_t)(sumsq / BSP_ADC_LEN));

  if (min_mv != NULL)  { *min_mv = bsp_adc_raw_to_mv(vmin); }
  if (max_mv != NULL)  { *max_mv = bsp_adc_raw_to_mv(vmax); }
  if (mean_mv != NULL) { *mean_mv = bsp_adc_raw_to_mv((uint16_t)mean); }
  if (rms_mv != NULL)  { *rms_mv = bsp_adc_raw_to_mv((uint16_t)ms); }
}
