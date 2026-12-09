/**
  ******************************************************************************
  * @file    bsp_timer.c
  * @brief   TIM3 PWM / TIM4 input capture
  *
  *  TIM3 is clocked from APB1 x2 = 96 MHz.  PSC = 95 gives a 1 MHz counter,
  *  so one tick = 1 us and the ARR value is directly the period in us.
  *  TIM4 is clocked the same way (1 MHz, 16 bit, 65.5 ms wrap).
  ******************************************************************************
  */

#include "bsp_timer.h"
#include "tim.h"
#include <string.h>

typedef enum {
  SIG_OFF = 0,
  SIG_DC,
  SIG_SQUARE
} sig_mode_t;

static volatile sig_mode_t s_sig_mode;
static volatile uint32_t s_sig_half;    /* carrier periods per half tone period */
static volatile uint32_t s_sig_count;
static volatile uint32_t s_carrier_hz = 10000U;
static volatile uint32_t s_tone_hz = 25U;

static volatile uint8_t s_ic_echo_mode;
static volatile uint8_t s_ic_started;

/* echo capture */
static volatile uint8_t s_echo_state;   /* 0 = wait rising, 1 = wait falling */
static volatile uint32_t s_echo_rise;
static volatile uint32_t s_echo_us;
static volatile uint8_t s_echo_valid;

/* frequency capture */
static volatile uint32_t s_ic_prev_rise;
static volatile uint32_t s_ic_rise;
static volatile uint32_t s_ic_fall;
static volatile uint32_t s_ic_ovf;
static volatile uint32_t s_ic_period;
static volatile uint32_t s_ic_high;
static volatile uint8_t s_ic_have_rise;
static volatile uint8_t s_ic_wait_fall;

static void sig_gpio_init(void)
{
  GPIO_InitTypeDef gpio = {0};

  __HAL_RCC_GPIOB_CLK_ENABLE();
  gpio.Pin = GPIO_PIN_4 | GPIO_PIN_5;
  gpio.Mode = GPIO_MODE_AF_PP;
  gpio.Pull = GPIO_NOPULL;
  gpio.Speed = GPIO_SPEED_FREQ_HIGH;
  gpio.Alternate = GPIO_AF2_TIM3;
  HAL_GPIO_Init(GPIOB, &gpio);
}

static void ic_gpio_init(void)
{
  GPIO_InitTypeDef gpio = {0};

  __HAL_RCC_GPIOB_CLK_ENABLE();
  gpio.Pin = ECHO_Pin;
  gpio.Mode = GPIO_MODE_AF_PP;
  gpio.Pull = GPIO_PULLDOWN;
  gpio.Speed = GPIO_SPEED_FREQ_HIGH;
  gpio.Alternate = GPIO_AF2_TIM4;
  HAL_GPIO_Init(ECHO_GPIO_Port, &gpio);
}

static void tim3_pwm_init(void)
{
  TIM_OC_InitTypeDef oc = {0};

  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 95U;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 99U; /* 10 kHz */
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  (void)HAL_TIM_PWM_Init(&htim3);

  oc.OCMode = TIM_OCMODE_PWM1;
  oc.Pulse = 0U;
  oc.OCPolarity = TIM_OCPOLARITY_HIGH;
  oc.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  oc.OCFastMode = TIM_OCFAST_DISABLE;
  oc.OCIdleState = TIM_OCIDLESTATE_RESET;
  oc.OCNIdleState = TIM_OCNIDLESTATE_RESET;
  (void)HAL_TIM_PWM_ConfigChannel(&htim3, &oc, TIM_CHANNEL_1);
  (void)HAL_TIM_PWM_ConfigChannel(&htim3, &oc, TIM_CHANNEL_2);

  {
    TIM_MasterConfigTypeDef master = {0};
    master.MasterOutputTrigger = TIM_TRGO_UPDATE; /* ADC1 external trigger */
    master.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
    (void)HAL_TIMEx_MasterConfigSynchronization(&htim3, &master);
  }

  (void)HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
  (void)HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);

  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 50U);
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, 50U);

  /* update interrupt drives the AC test signal synthesis */
  HAL_NVIC_SetPriority(TIM3_IRQn, 2, 0);
  HAL_NVIC_EnableIRQ(TIM3_IRQn);
  (void)HAL_TIM_Base_Start_IT(&htim3);
}

static void tim4_ic_init(void)
{
  TIM_IC_InitTypeDef ic = {0};

  htim4.Instance = TIM4;
  htim4.Init.Prescaler = 95U;
  htim4.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim4.Init.Period = 0xFFFFU;
  htim4.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim4.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  (void)HAL_TIM_IC_Init(&htim4);

  ic.ICPolarity = TIM_INPUTCHANNELPOLARITY_RISING;
  ic.ICSelection = TIM_ICSELECTION_DIRECTTI;
  ic.ICPrescaler = TIM_ICPSC_DIV1;
  ic.ICFilter = 0U;
  (void)HAL_TIM_IC_ConfigChannel(&htim4, &ic, TIM_CHANNEL_3);

  HAL_NVIC_SetPriority(TIM4_IRQn, 2, 0);
  HAL_NVIC_EnableIRQ(TIM4_IRQn);
  (void)HAL_TIM_IC_Start_IT(&htim4, TIM_CHANNEL_3);
  (void)HAL_TIM_Base_Start_IT(&htim4);
  s_ic_started = 1U;
}

void bsp_timer_init(void)
{
  sig_gpio_init();
  ic_gpio_init();
  tim3_pwm_init();
  tim4_ic_init();

  s_sig_mode = SIG_DC;
  s_carrier_hz = 10000U;
  __HAL_TIM_SET_AUTORELOAD(&htim3, 99U);
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 50U);
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, 50U);
}

void bsp_timer_set_carrier(uint32_t freq_hz)
{
  uint32_t arr;

  if (freq_hz < 1000U) {
    freq_hz = 1000U;
  }
  if (freq_hz > 50000U) {
    freq_hz = 50000U;
  }
  arr = 1000000U / freq_hz;
  if (arr < 2U) {
    arr = 2U;
  }
  s_carrier_hz = 1000000U / arr;
  __HAL_TIM_SET_AUTORELOAD(&htim3, arr - 1U);
  s_sig_half = s_carrier_hz / (2U * s_tone_hz);
  if (s_sig_half < 2U) {
    s_sig_half = 2U;
  }
}

uint32_t bsp_timer_carrier(void)
{
  return s_carrier_hz;
}

void bsp_timer_pwm(uint32_t freq_hz, uint16_t duty_permille)
{
  uint32_t arr;

  if (freq_hz < 15U) {
    freq_hz = 15U;
  }
  if (freq_hz > 100000U) {
    freq_hz = 100000U;
  }
  if (duty_permille > 1000U) {
    duty_permille = 1000U;
  }
  arr = 1000000U / freq_hz;
  if (arr < 2U) {
    arr = 2U;
  }
  __HAL_TIM_SET_AUTORELOAD(&htim3, arr - 1U);
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, (arr * duty_permille) / 1000U);
}

void bsp_timer_pwm_off(void)
{
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, 0U);
}

void bsp_timer_sig_dc(uint16_t duty_permille)
{
  if (duty_permille > 1000U) {
    duty_permille = 1000U;
  }
  uint32_t arr = __HAL_TIM_GET_AUTORELOAD(&htim3) + 1U;
  s_sig_mode = SIG_DC;
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, (arr * duty_permille) / 1000U);
}

void bsp_timer_sig_square(uint32_t tone_hz)
{
  if (tone_hz < 1U) {
    tone_hz = 1U;
  }
  if (tone_hz > 5000U) {
    tone_hz = 5000U;
  }
  s_tone_hz = tone_hz;
  s_sig_half = s_carrier_hz / (2U * s_tone_hz);
  if (s_sig_half < 2U) {
    s_sig_half = 2U;
  }
  s_sig_count = 0U;
  s_sig_mode = SIG_SQUARE;
}

void bsp_timer_sig_off(void)
{
  s_sig_mode = SIG_OFF;
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0U);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM3) {
    if (s_sig_mode == SIG_SQUARE) {
      s_sig_count++;
      if (s_sig_count >= s_sig_half) {
        s_sig_count = 0U;
        {
          uint32_t arr = __HAL_TIM_GET_AUTORELOAD(&htim3) + 1U;
          uint32_t cc = __HAL_TIM_GET_COMPARE(&htim3, TIM_CHANNEL_1);
          if (cc > (arr / 2U)) {
            __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, (arr * 10U) / 100U);
          } else {
            __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, (arr * 90U) / 100U);
          }
        }
      }
    }
  } else if (htim->Instance == TIM4) {
    s_ic_ovf++;
  }
}

void bsp_timer_echo_mode(uint8_t on)
{
  s_ic_echo_mode = (on != 0U) ? 1U : 0U;
  s_echo_state = 0U;
  s_echo_valid = 0U;
  s_ic_have_rise = 0U;
  s_ic_wait_fall = 0U;
  __HAL_TIM_SET_CAPTUREPOLARITY(&htim4, TIM_CHANNEL_3, TIM_INPUTCHANNELPOLARITY_RISING);
  if (s_ic_started == 0U) {
    (void)HAL_TIM_IC_Start_IT(&htim4, TIM_CHANNEL_3);
    (void)HAL_TIM_Base_Start_IT(&htim4);
    s_ic_started = 1U;
  }
}

uint8_t bsp_timer_echo_width(uint32_t *width_us)
{
  if ((s_echo_valid == 0U) || (width_us == NULL)) {
    return 0U;
  }
  *width_us = s_echo_us;
  s_echo_valid = 0U;
  return 1U;
}

uint32_t bsp_timer_echo_last_us(void)
{
  return s_echo_us;
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
  uint32_t ccr;

  if ((htim->Instance != TIM4) || (htim->Channel != HAL_TIM_ACTIVE_CHANNEL_3)) {
    return;
  }
  ccr = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_3);

  if (s_ic_echo_mode != 0U) {
    if (s_echo_state == 0U) {
      s_echo_rise = ccr;
      s_echo_state = 1U;
      __HAL_TIM_SET_CAPTUREPOLARITY(htim, TIM_CHANNEL_3, TIM_INPUTCHANNELPOLARITY_FALLING);
    } else {
      uint32_t width = (ccr >= s_echo_rise) ? (ccr - s_echo_rise)
                                            : (0x10000U + ccr - s_echo_rise);
      s_echo_us = width;
      s_echo_valid = 1U;
      s_echo_state = 0U;
      __HAL_TIM_SET_CAPTUREPOLARITY(htim, TIM_CHANNEL_3, TIM_INPUTCHANNELPOLARITY_RISING);
    }
    return;
  }

  /* frequency / duty measurement: alternate between rising and falling edges */
  if (s_ic_wait_fall == 0U) {
    if (s_ic_have_rise != 0U) {
      uint32_t diff = (ccr >= s_ic_prev_rise) ? (ccr - s_ic_prev_rise)
                                              : (0x10000U + ccr - s_ic_prev_rise);
      s_ic_period = diff + (s_ic_ovf * 0x10000U);
      s_ic_ovf = 0U;
    }
    s_ic_prev_rise = ccr;
    s_ic_rise = ccr;
    s_ic_have_rise = 1U;
    s_ic_wait_fall = 1U;
    __HAL_TIM_SET_CAPTUREPOLARITY(htim, TIM_CHANNEL_3, TIM_INPUTCHANNELPOLARITY_FALLING);
  } else {
    s_ic_fall = ccr;
    s_ic_high = (ccr >= s_ic_rise) ? (ccr - s_ic_rise)
                                   : (0x10000U + ccr - s_ic_rise);
    s_ic_wait_fall = 0U;
    __HAL_TIM_SET_CAPTUREPOLARITY(htim, TIM_CHANNEL_3, TIM_INPUTCHANNELPOLARITY_RISING);
  }
}

void bsp_timer_ic_start(void)
{
  s_ic_echo_mode = 0U;
  s_ic_have_rise = 0U;
  s_ic_wait_fall = 0U;
  s_ic_ovf = 0U;
  s_ic_period = 0U;
  __HAL_TIM_SET_CAPTUREPOLARITY(&htim4, TIM_CHANNEL_3, TIM_INPUTCHANNELPOLARITY_RISING);
  if (s_ic_started == 0U) {
    (void)HAL_TIM_IC_Start_IT(&htim4, TIM_CHANNEL_3);
    (void)HAL_TIM_Base_Start_IT(&htim4);
    s_ic_started = 1U;
  }
}

void bsp_timer_ic_stop(void)
{
  (void)HAL_TIM_IC_Stop_IT(&htim4, TIM_CHANNEL_3);
  (void)HAL_TIM_Base_Stop_IT(&htim4);
  s_ic_started = 0U;
}

uint8_t bsp_timer_ic_read(uint32_t *freq_hz, uint16_t *duty_permille)
{
  uint32_t period;
  uint32_t high;

  if ((freq_hz == NULL) || (duty_permille == NULL)) {
    return 0U;
  }
  period = s_ic_period;
  high = s_ic_high;
  if ((period < 10U) || (period > 60000000U)) {
    return 0U;
  }
  *freq_hz = 1000000U / period;
  *duty_permille = (uint16_t)((high * 1000U) / period);
  return 1U;
}
