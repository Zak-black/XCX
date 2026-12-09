/**
  ******************************************************************************
  * @file    bsp_i2c.c
  * @brief   I2C1 helpers (PB6 = SCL, PB7 = SDA, 100 kHz)
  ******************************************************************************
  */

#include "bsp_i2c.h"
#include "i2c.h"
#include "bsp_system.h"

#define I2C_TIMEOUT 25U

void bsp_i2c_init(void)
{
  /* the CubeMX MX_I2C1_Init() already configured 100 kHz */
}

uint8_t bsp_i2c_probe(uint8_t addr)
{
  if (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(addr << 1), 2U, I2C_TIMEOUT) == HAL_OK) {
    return 1U;
  }
  return 0U;
}

uint8_t bsp_i2c_write(uint8_t addr, const uint8_t *data, uint16_t len)
{
  if ((data == NULL) || (len == 0U)) {
    return 0U;
  }
  if (HAL_I2C_Master_Transmit(&hi2c1, (uint16_t)(addr << 1), (uint8_t *)data, len, I2C_TIMEOUT) != HAL_OK) {
    bsp_i2c_bus_recover();
    return 0U;
  }
  return 1U;
}

uint8_t bsp_i2c_read(uint8_t addr, uint8_t *data, uint16_t len)
{
  if ((data == NULL) || (len == 0U)) {
    return 0U;
  }
  if (HAL_I2C_Master_Receive(&hi2c1, (uint16_t)(addr << 1), data, len, I2C_TIMEOUT) != HAL_OK) {
    bsp_i2c_bus_recover();
    return 0U;
  }
  return 1U;
}

uint8_t bsp_i2c_write_reg(uint8_t addr, uint8_t reg, const uint8_t *data, uint16_t len)
{
  uint8_t buf[16];

  if (len > (uint16_t)(sizeof(buf) - 1U)) {
    return 0U;
  }
  buf[0] = reg;
  if (len > 0U) {
    for (uint16_t i = 0U; i < len; i++) {
      buf[i + 1U] = data[i];
    }
  }
  return bsp_i2c_write(addr, buf, (uint16_t)(len + 1U));
}

uint8_t bsp_i2c_read_reg(uint8_t addr, uint8_t reg, uint8_t *data, uint16_t len)
{
  if (HAL_I2C_Master_Transmit(&hi2c1, (uint16_t)(addr << 1), &reg, 1U, I2C_TIMEOUT) != HAL_OK) {
    bsp_i2c_bus_recover();
    return 0U;
  }
  if (HAL_I2C_Master_Receive(&hi2c1, (uint16_t)(addr << 1), data, len, I2C_TIMEOUT) != HAL_OK) {
    bsp_i2c_bus_recover();
    return 0U;
  }
  return 1U;
}

uint8_t bsp_i2c_scan(uint8_t *found, uint8_t max_devices)
{
  uint8_t n = 0U;
  uint8_t addr;

  for (addr = 0x08U; addr < 0x78U; addr++) {
    if (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(addr << 1), 1U, 5U) == HAL_OK) {
      if ((found != NULL) && (n < max_devices)) {
        found[n] = addr;
      }
      n++;
    }
  }
  return n;
}

void bsp_i2c_bus_recover(void)
{
  GPIO_InitTypeDef gpio = {0};
  uint8_t i;

  (void)HAL_I2C_DeInit(&hi2c1);

  gpio.Pin = GPIO_PIN_6 | GPIO_PIN_7;
  gpio.Mode = GPIO_MODE_OUTPUT_OD;
  gpio.Pull = GPIO_PULLUP;
  gpio.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &gpio);

  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET);
  for (i = 0U; i < 9U; i++) {
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_RESET);
    bsp_delay_us(5U);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_SET);
    bsp_delay_us(5U);
  }
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_SET);
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET);
  bsp_delay_us(10U);

  (void)HAL_I2C_Init(&hi2c1);
}
