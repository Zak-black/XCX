/**
  ******************************************************************************
  * @file    bsp_led.c
  * @brief   LED / RGB LED driver
  *
  *  LED1 -> PC14, LED2 -> PC15  (push-pull, high = on)
  *  RGB  -> PA0/PA1/PA2 = TIM2_CH1/CH2/CH3 (AF1), 20 kHz PWM
  ******************************************************************************
  */

#include "bsp_led.h"
#include "tim.h"

#define RGB_PWM_PERIOD 4799U /* 96 MHz / 4800 = 20 kHz */

static uint16_t s_r, s_g, s_b;

static void rgb_gpio_init(void)
{
  GPIO_InitTypeDef gpio = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();
  gpio.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2;
  gpio.Mode = GPIO_MODE_AF_PP;
  gpio.Pull = GPIO_NOPULL;
  gpio.Speed = GPIO_SPEED_FREQ_HIGH;
  gpio.Alternate = GPIO_AF1_TIM2;
  HAL_GPIO_Init(GPIOA, &gpio);
}

void bsp_led_init(void)
{
  TIM_OC_InitTypeDef oc = {0};

  rgb_gpio_init();

  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 0U;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = RGB_PWM_PERIOD;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  (void)HAL_TIM_PWM_Init(&htim2);

  oc.OCMode = TIM_OCMODE_PWM1;
  oc.Pulse = 0U;
  oc.OCPolarity = TIM_OCPOLARITY_HIGH;
  oc.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  oc.OCFastMode = TIM_OCFAST_DISABLE;
  oc.OCIdleState = TIM_OCIDLESTATE_RESET;
  oc.OCNIdleState = TIM_OCNIDLESTATE_RESET;
  (void)HAL_TIM_PWM_ConfigChannel(&htim2, &oc, TIM_CHANNEL_1);
  (void)HAL_TIM_PWM_ConfigChannel(&htim2, &oc, TIM_CHANNEL_2);
  (void)HAL_TIM_PWM_ConfigChannel(&htim2, &oc, TIM_CHANNEL_3);

  (void)HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
  (void)HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
  (void)HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_3);

  bsp_led_set(BSP_LED1, 0U);
  bsp_led_set(BSP_LED2, 0U);
  bsp_rgb_off();
}

void bsp_led_set(uint8_t led, uint8_t on)
{
  if (led == BSP_LED1) {
    HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, (on != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET);
  } else {
    HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, (on != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET);
  }
}

void bsp_led_toggle(uint8_t led)
{
  if (led == BSP_LED1) {
    HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);
  } else {
    HAL_GPIO_TogglePin(LED2_GPIO_Port, LED2_Pin);
  }
}

void bsp_rgb_write(uint8_t r, uint8_t g, uint8_t b)
{
  s_r = (uint16_t)((uint32_t)r * RGB_PWM_PERIOD / 255U);
  s_g = (uint16_t)((uint32_t)g * RGB_PWM_PERIOD / 255U);
  s_b = (uint16_t)((uint32_t)b * RGB_PWM_PERIOD / 255U);

  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, s_r);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, s_g);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, s_b);
}

void bsp_rgb_off(void)
{
  bsp_rgb_write(0U, 0U, 0U);
}

uint16_t bsp_rgb_get_r(void) { return s_r; }
uint16_t bsp_rgb_get_g(void) { return s_g; }
uint16_t bsp_rgb_get_b(void) { return s_b; }
