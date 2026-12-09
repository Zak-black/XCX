/**
  ******************************************************************************
  * @file    bsp_system.c
  * @brief   Clock tree and time base
  *
  * The CubeMX project is generated for 16 MHz HSI only (kept simple so that the
  * .ioc stays regenerable).  This BSP raises SYSCLK to 96 MHz in the
  * "USER CODE BEGIN SysInit" section, before any peripheral is initialised.
  *
  *    HSI 16 MHz / M(8) = 2 MHz  ->  * N(192) = 384 MHz  -> / P(4) = 96 MHz
  *    AHB  = 96 MHz
  *    APB1 = 48 MHz  (timers x2 = 96 MHz)
  *    APB2 = 96 MHz
  ******************************************************************************
  */

#include "bsp_system.h"

static uint8_t s_dwt_ready;

void bsp_system_clock_init(void)
{
  RCC_OscInitTypeDef osc = {0};
  RCC_ClkInitTypeDef clk = {0};

  /* CubeMX already generates the 96 MHz PLL in SystemClock_Config();
     only reconfigure when the project is generated for another clock. */
  if (HAL_RCC_GetSysClockFreq() == 96000000U) {
    return;
  }

  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  osc.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  osc.HSIState = RCC_HSI_ON;
  osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  osc.PLL.PLLState = RCC_PLL_ON;
  osc.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  osc.PLL.PLLM = 8U;
  osc.PLL.PLLN = 192U;
  osc.PLL.PLLP = RCC_PLLP_DIV4;
  osc.PLL.PLLQ = 8U;
  if (HAL_RCC_OscConfig(&osc) != HAL_OK) {
    Error_Handler();
  }

  clk.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                  RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
  clk.APB1CLKDivider = RCC_HCLK_DIV2;
  clk.APB2CLKDivider = RCC_HCLK_DIV1;
  if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_3) != HAL_OK) {
    Error_Handler();
  }

  /* keep the HAL tick at 1 kHz with the new core clock */
  HAL_SYSTICK_Config(SystemCoreClock / 1000U);
}

void bsp_system_init(void)
{
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CYCCNT = 0U;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
  s_dwt_ready = 1U;
}

uint32_t bsp_millis(void)
{
  return HAL_GetTick();
}

uint32_t bsp_micros(void)
{
  if (s_dwt_ready == 0U) {
    return HAL_GetTick() * 1000U;
  }
  return DWT->CYCCNT / (SystemCoreClock / 1000000U);
}

void bsp_delay_us(uint32_t us)
{
  uint32_t start;

  if (us == 0U) {
    return;
  }
  if (s_dwt_ready == 0U) {
    HAL_Delay((us / 1000U) + 1U);
    return;
  }
  start = DWT->CYCCNT;
  while ((DWT->CYCCNT - start) < (us * (SystemCoreClock / 1000000U))) {
    __NOP();
  }
}

void bsp_delay_ms(uint32_t ms)
{
  HAL_Delay(ms);
}
