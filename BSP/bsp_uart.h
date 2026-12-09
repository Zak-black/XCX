/**
  ******************************************************************************
  * @file    bsp_uart.h
  * @brief   USART1 (PA9/PA10, 115200 8N1) with RX ring buffer and frame parser
  ******************************************************************************
  */
#ifndef __BSP_UART_H
#define __BSP_UART_H

#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BSP_UART_RX_SIZE 512U
#define BSP_UART_LINE_SIZE 128U

void bsp_uart_init(void);

uint16_t bsp_uart_available(void);
int bsp_uart_read(void); /* -1 when empty */
void bsp_uart_flush_rx(void);

void bsp_uart_write(const void *data, uint16_t len);
void bsp_uart_puts(const char *s);
int bsp_uart_printf(const char *fmt, ...);

/* Returns 1 and fills buf (without CR/LF) when a complete line was received. */
int bsp_uart_getline(char *buf, uint16_t max_len);

/* Sends "$<payload>*<XOR>\r\n" (the payload must not contain '$', '*'). */
void bsp_uart_send_frame(const char *payload);

uint8_t bsp_uart_checksum(const char *s, uint16_t len);

/* Diagnostic counters */
uint32_t bsp_uart_rx_bytes(void);
uint32_t bsp_uart_tx_bytes(void);

#ifdef __cplusplus
}
#endif
#endif /* __BSP_UART_H */
