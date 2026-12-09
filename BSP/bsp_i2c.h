/**
  ******************************************************************************
  * @file    bsp_i2c.h
  * @brief   I2C1 (PB6/PB7) helpers with bus scan and recovery
  ******************************************************************************
  */
#ifndef __BSP_I2C_H
#define __BSP_I2C_H

#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

void bsp_i2c_init(void);

/* Returns the number of devices found and fills "found" with 7-bit addresses. */
uint8_t bsp_i2c_scan(uint8_t *found, uint8_t max_devices);

uint8_t bsp_i2c_write(uint8_t addr, const uint8_t *data, uint16_t len);
uint8_t bsp_i2c_read(uint8_t addr, uint8_t *data, uint16_t len);
uint8_t bsp_i2c_write_reg(uint8_t addr, uint8_t reg, const uint8_t *data, uint16_t len);
uint8_t bsp_i2c_read_reg(uint8_t addr, uint8_t reg, uint8_t *data, uint16_t len);
uint8_t bsp_i2c_probe(uint8_t addr);

/* Clocks 9 pulses on SCL when SDA is stuck low, then re-initialises the bus. */
void bsp_i2c_bus_recover(void);

#ifdef __cplusplus
}
#endif
#endif /* __BSP_I2C_H */
