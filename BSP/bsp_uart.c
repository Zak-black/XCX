/**
  ******************************************************************************
  * @file    bsp_uart.c
  * @brief   USART1 driver with interrupt RX and a simple framed protocol
  *
  *  Protocol (both directions):
  *    $PAYLOAD*CS\r\n     CS = XOR of every payload byte, two hex digits
  *  Plain text lines (without '$') are also accepted.
  ******************************************************************************
  */

#include "bsp_uart.h"
#include "usart.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static volatile uint8_t s_rx_buf[BSP_UART_RX_SIZE];
static volatile uint16_t s_rx_head;
static volatile uint16_t s_rx_tail;
static uint8_t s_rx_byte;
static volatile uint32_t s_rx_count;
static volatile uint32_t s_tx_count;

static char s_line[BSP_UART_LINE_SIZE];
static uint16_t s_line_len;

static void uart_push(uint8_t b)
{
  uint16_t next = (uint16_t)((s_rx_head + 1U) % BSP_UART_RX_SIZE);

  if (next != s_rx_tail) {
    s_rx_buf[s_rx_head] = b;
    s_rx_head = next;
  }
}

void bsp_uart_init(void)
{
  s_rx_head = 0U;
  s_rx_tail = 0U;
  s_line_len = 0U;
  s_rx_count = 0U;
  s_tx_count = 0U;
  (void)HAL_UART_Receive_IT(&huart1, &s_rx_byte, 1U);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1) {
    s_rx_count++;
    uart_push(s_rx_byte);
    (void)HAL_UART_Receive_IT(huart, &s_rx_byte, 1U);
  }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1) {
    __HAL_UART_CLEAR_OREFLAG(huart);
    (void)HAL_UART_Receive_IT(huart, &s_rx_byte, 1U);
  }
}

uint16_t bsp_uart_available(void)
{
  return (uint16_t)((s_rx_head + BSP_UART_RX_SIZE - s_rx_tail) % BSP_UART_RX_SIZE);
}

int bsp_uart_read(void)
{
  int v;

  if (s_rx_tail == s_rx_head) {
    return -1;
  }
  v = s_rx_buf[s_rx_tail];
  s_rx_tail = (uint16_t)((s_rx_tail + 1U) % BSP_UART_RX_SIZE);
  return v;
}

void bsp_uart_flush_rx(void)
{
  s_rx_tail = s_rx_head;
  s_line_len = 0U;
}

void bsp_uart_write(const void *data, uint16_t len)
{
  if ((data != NULL) && (len > 0U)) {
    if (HAL_UART_Transmit(&huart1, (uint8_t *)data, len, 100U) == HAL_OK) {
      s_tx_count += len;
    }
  }
}

void bsp_uart_puts(const char *s)
{
  if (s != NULL) {
    bsp_uart_write(s, (uint16_t)strlen(s));
  }
}

int bsp_uart_printf(const char *fmt, ...)
{
  char buf[192];
  va_list ap;
  int n;

  va_start(ap, fmt);
  n = vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  if (n > 0) {
    bsp_uart_write(buf, (uint16_t)((n < (int)sizeof(buf)) ? n : (int)sizeof(buf) - 1));
  }
  return n;
}

/* printf() retarget used by syscalls.c */
int __io_putchar(int ch)
{
  uint8_t c = (uint8_t)ch;
  if (HAL_UART_Transmit(&huart1, &c, 1U, 100U) == HAL_OK) {
    s_tx_count++;
  }
  return ch;
}

int bsp_uart_getline(char *buf, uint16_t max_len)
{
  int c;

  if ((buf == NULL) || (max_len < 2U)) {
    return 0;
  }

  while ((c = bsp_uart_read()) >= 0) {
    if ((c == '\n') || (c == '\r')) {
      if (s_line_len > 0U) {
        uint16_t n = (s_line_len < (uint16_t)(max_len - 1U)) ? s_line_len : (uint16_t)(max_len - 1U);
        memcpy(buf, s_line, n);
        buf[n] = '\0';
        s_line_len = 0U;
        return 1;
      }
      continue;
    }
    if (s_line_len < (BSP_UART_LINE_SIZE - 1U)) {
      s_line[s_line_len++] = (char)c;
    } else {
      /* overflow: restart the line */
      s_line_len = 0U;
    }
  }
  return 0;
}

uint32_t bsp_uart_rx_bytes(void)
{
  return s_rx_count;
}

uint32_t bsp_uart_tx_bytes(void)
{
  return s_tx_count;
}

uint8_t bsp_uart_checksum(const char *s, uint16_t len)
{
  uint8_t cs = 0U;
  uint16_t i;

  for (i = 0U; i < len; i++) {
    cs ^= (uint8_t)s[i];
  }
  return cs;
}

void bsp_uart_send_frame(const char *payload)
{
  char out[BSP_UART_LINE_SIZE + 8U];
  uint16_t len;
  uint8_t cs;

  if (payload == NULL) {
    return;
  }
  len = (uint16_t)strlen(payload);
  if (len > BSP_UART_LINE_SIZE) {
    len = BSP_UART_LINE_SIZE;
  }
  cs = bsp_uart_checksum(payload, len);
  (void)snprintf(out, sizeof(out), "$%.*s*%02X\r\n", (int)len, payload, (unsigned)cs);
  bsp_uart_puts(out);
}
