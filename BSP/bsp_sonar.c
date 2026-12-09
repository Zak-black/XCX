/**
  ******************************************************************************
  * @file    bsp_sonar.c
  * @brief   HC-SR04 + I2C ultrasonic sensor abstraction
  *
  *  HC-SR04 : TRIG PB9 (GPIO out), ECHO PB8 (TIM4_CH3 input capture, 1 MHz)
  *            distance_cm = pulse_us / 58
  *
  *  I2C SRF02 compatible (0x70): write {0x00, 0x51}, wait 70 ms, read 0x02..0x03
  *  I2C RCWL-1601 (0x57)      : write {0x00, 0x01}, wait 100 ms, read 0x00..0x01
  *
  *  If the I2C module is not present the driver automatically falls back to the
  *  on-board HC-SR04 header.
  ******************************************************************************
  */

#include "bsp_sonar.h"
#include "bsp_i2c.h"
#include "bsp_timer.h"
#include "bsp_system.h"

#define SRF02_ADDR   0x70U
#define RCWL_ADDR    0x57U

static sonar_src_t s_src = SONAR_SRC_NONE;

static uint8_t hcsr04_read_mm(uint16_t *mm)
{
  uint32_t us;
  uint32_t start;

  bsp_timer_echo_mode(1U);

  HAL_GPIO_WritePin(TRIG_GPIO_Port, TRIG_Pin, GPIO_PIN_SET);
  bsp_delay_us(12U);
  HAL_GPIO_WritePin(TRIG_GPIO_Port, TRIG_Pin, GPIO_PIN_RESET);

  start = bsp_millis();
  while ((bsp_millis() - start) < 60U) {
    if (bsp_timer_echo_width(&us) != 0U) {
      if ((us < 100U) || (us > 38000U)) {
        return 0U;
      }
      *mm = (uint16_t)((us * 10U) / 58U);
      return 1U;
    }
    bsp_delay_us(50U);
  }
  return 0U;
}

static uint8_t srf02_read_mm(uint16_t *mm)
{
  uint8_t cmd[2] = {0x00U, 0x51U}; /* 0x51 = range in cm */
  uint8_t rx[2];

  if (bsp_i2c_write(SRF02_ADDR, cmd, 2U) == 0U) {
    return 0U;
  }
  bsp_delay_ms(70U);
  if (bsp_i2c_read_reg(SRF02_ADDR, 0x02U, rx, 2U) == 0U) {
    return 0U;
  }
  *mm = (uint16_t)((((uint16_t)rx[0] << 8) | rx[1]) * 10U);
  return 1U;
}

static uint8_t rcwl_read_mm(uint16_t *mm)
{
  uint8_t cmd[2] = {0x00U, 0x01U};
  uint8_t rx[2];

  if (bsp_i2c_write(RCWL_ADDR, cmd, 2U) == 0U) {
    return 0U;
  }
  bsp_delay_ms(100U);
  if (bsp_i2c_read_reg(RCWL_ADDR, 0x00U, rx, 2U) == 0U) {
    return 0U;
  }
  *mm = (uint16_t)(((uint16_t)rx[0] << 8) | rx[1]);
  return 1U;
}

void bsp_sonar_init(void)
{
  HAL_GPIO_WritePin(TRIG_GPIO_Port, TRIG_Pin, GPIO_PIN_RESET);
  s_src = SONAR_SRC_NONE;
}

sonar_src_t bsp_sonar_detect(void)
{
  s_src = SONAR_SRC_HCSR04;

  if (bsp_i2c_probe(SRF02_ADDR) != 0U) {
    s_src = SONAR_SRC_SRF02;
  } else if (bsp_i2c_probe(RCWL_ADDR) != 0U) {
    s_src = SONAR_SRC_RCWL1601;
  }
  return s_src;
}

sonar_src_t bsp_sonar_source(void)
{
  return s_src;
}

uint8_t bsp_sonar_set_source(sonar_src_t src)
{
  if ((src < SONAR_SRC_HCSR04) || (src > SONAR_SRC_RCWL1601)) {
    return 0U;
  }
  s_src = src;
  return 1U;
}

uint8_t bsp_sonar_read_mm(uint16_t *mm)
{
  if (mm == NULL) {
    return 0U;
  }
  switch (s_src) {
    case SONAR_SRC_HCSR04:   return hcsr04_read_mm(mm);
    case SONAR_SRC_SRF02:    return srf02_read_mm(mm);
    case SONAR_SRC_RCWL1601: return rcwl_read_mm(mm);
    default:                 return 0U;
  }
}

const char *bsp_sonar_name(sonar_src_t src)
{
  switch (src) {
    case SONAR_SRC_HCSR04:   return "HC-SR04";
    case SONAR_SRC_SRF02:    return "SRF02 I2C";
    case SONAR_SRC_RCWL1601: return "RCWL-1601";
    default:                 return "NONE";
  }
}
