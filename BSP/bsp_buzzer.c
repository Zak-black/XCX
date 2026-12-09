/**
  ******************************************************************************
  * @file    bsp_buzzer.c
  * @brief   Buzzer driver: PA3 = TIM9_CH2 (AF3)
  *
  *  A3 buzzer is driven by an S8050 NPN through R4 (1 k).  The buzzer is
  *  connected between 3V3 and the collector, so a HIGH level on PA3 turns it
  *  on.  PWM allows a passive buzzer to produce different tones.
  *
  *  TIM9 runs from APB2 (96 MHz), PSC = 95 => 1 MHz counter.
  *  ARR = 1e6 / f, so a 1 kHz tone has a resolution of 1 us.
  ******************************************************************************
  */

#include "bsp_buzzer.h"
#include "tim.h"

#define BUZZER_TIMER_CLK 1000000U
static uint16_t s_freq;

static void buzzer_gpio_init(void)
{
  GPIO_InitTypeDef gpio = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();
  gpio.Pin = BEEP_Pin;
  gpio.Mode = GPIO_MODE_AF_PP;
  gpio.Pull = GPIO_NOPULL;
  gpio.Speed = GPIO_SPEED_FREQ_HIGH;
  gpio.Alternate = GPIO_AF3_TIM9;
  HAL_GPIO_Init(BEEP_GPIO_Port, &gpio);
}

void bsp_buzzer_init(void)
{
  TIM_OC_InitTypeDef oc = {0};

  buzzer_gpio_init();

  htim9.Instance = TIM9;
  htim9.Init.Prescaler = 95U;
  htim9.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim9.Init.Period = 999U;
  htim9.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim9.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  (void)HAL_TIM_PWM_Init(&htim9);

  oc.OCMode = TIM_OCMODE_PWM1;
  oc.Pulse = 0U;
  oc.OCPolarity = TIM_OCPOLARITY_HIGH;
  oc.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  oc.OCFastMode = TIM_OCFAST_DISABLE;
  oc.OCIdleState = TIM_OCIDLESTATE_RESET;
  oc.OCNIdleState = TIM_OCNIDLESTATE_RESET;
  (void)HAL_TIM_PWM_ConfigChannel(&htim9, &oc, TIM_CHANNEL_2);
  (void)HAL_TIM_PWM_Start(&htim9, TIM_CHANNEL_2);

  bsp_buzzer_off();
}

void bsp_buzzer_tone(uint16_t freq_hz, uint8_t duty_percent)
{
  uint32_t arr;

  if ((freq_hz == 0U) || (duty_percent == 0U)) {
    bsp_buzzer_off();
    return;
  }
  if (freq_hz > 20000U) {
    freq_hz = 20000U;
  }
  if (freq_hz < 20U) {
    freq_hz = 20U;
  }
  if (duty_percent > 100U) {
    duty_percent = 100U;
  }

  arr = BUZZER_TIMER_CLK / freq_hz;
  if (arr < 2U) {
    arr = 2U;
  }
  if (arr > 65535U) {
    arr = 65535U;
  }

  __HAL_TIM_SET_AUTORELOAD(&htim9, arr - 1U);
  __HAL_TIM_SET_COMPARE(&htim9, TIM_CHANNEL_2, (arr * duty_percent) / 100U);
  s_freq = freq_hz;
}

void bsp_buzzer_off(void)
{
  __HAL_TIM_SET_COMPARE(&htim9, TIM_CHANNEL_2, 0U);
  s_freq = 0U;
}

uint16_t bsp_buzzer_get_freq(void)
{
  return s_freq;
}

void bsp_buzzer_note(uint8_t note)
{
  static const uint16_t notes[7] = {523U, 587U, 659U, 698U, 784U, 880U, 988U};

  if ((note >= 1U) && (note <= 7U)) {
    bsp_buzzer_tone(notes[note - 1U], 50U);
  } else {
    bsp_buzzer_off();
  }
}
