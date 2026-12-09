/**
  ******************************************************************************
  * @file    app_main.c
  * @brief   Scheduler, menu navigation and UART command handling
  *
  *  Navigation:
  *    KEY1 (PA11) : next task
  *    KEY2 (PA12) : previous task
  *    UART        : "TASK n", "NEXT", "PREV"
  *
  *  Other matrix keys are forwarded to the active task scene.
  ******************************************************************************
  */

#include "app_main.h"
#include "app_tasks.h"
#include "bsp_system.h"
#include "bsp_tft.h"
#include "bsp_led.h"
#include "bsp_buzzer.h"
#include "bsp_key.h"
#include "bsp_timer.h"
#include "bsp_adc.h"
#include "bsp_i2c.h"
#include "bsp_sonar.h"
#include "bsp_uart.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

static uint8_t s_task;
static uint8_t s_started;
static uint32_t s_last_scan;
static uint32_t s_beep_until;

static void app_handle_line(char *line);

void app_early_init(void)
{
  bsp_system_clock_init();
  bsp_system_init();
}

void app_set_task(uint8_t index)
{
  if (index >= APP_TASK_COUNT) {
    return;
  }
  if ((s_started != 0U) && (app_tasks[s_task].exit != NULL)) {
    app_tasks[s_task].exit();
  }
  s_task = index;
  if (app_tasks[s_task].enter != NULL) {
    app_tasks[s_task].enter();
  }
}

uint8_t app_get_task(void)
{
  return s_task;
}

void app_init(void)
{
  bsp_uart_init();
  bsp_led_init();
  bsp_buzzer_init();
  bsp_key_init();
  bsp_timer_init();
  bsp_adc_init();
  bsp_i2c_init();
  bsp_sonar_init();

  bsp_tft_init();
  bsp_tft_splash();
  HAL_Delay(1200);

  s_started = 1U;
  app_set_task(0U);

  bsp_uart_puts("\r\n===== SAST XCX_1.0 =====");
  bsp_uart_puts("\r\n8 demo scenes, K1/K2 to switch\r\n");
  bsp_uart_puts("Commands: TASK 1..8, NEXT, PREV, PING, LED r g b, BUZ f, ADC, SONAR, I2C, HELP\r\n");
}

void app_loop(void)
{
  uint32_t now = HAL_GetTick();
  bsp_key_event_t ev;
  char line[BSP_UART_LINE_SIZE];

  if ((now - s_last_scan) >= 5U) {
    s_last_scan = now;
    bsp_key_scan(now);
  }

  while (bsp_key_pop(&ev) != 0U) {
    if (ev.pressed != 0U) {
      uint8_t next = 0U;
      uint8_t prev = 0U;

      if ((ev.code == BSP_KEY_K1) || ((ev.code < 16U) && (bsp_key_char(ev.code) == '*'))) {
        next = 1U;
      } else if ((ev.code == BSP_KEY_K2) || ((ev.code < 16U) && (bsp_key_char(ev.code) == '#'))) {
        prev = 1U;
      }

      if (next != 0U) {
        app_set_task((uint8_t)((s_task + 1U) % APP_TASK_COUNT));
        bsp_buzzer_tone(1800U, 30U);
        s_beep_until = now + 40U;
        continue;
      }
      if (prev != 0U) {
        app_set_task((uint8_t)((s_task + APP_TASK_COUNT - 1U) % APP_TASK_COUNT));
        bsp_buzzer_tone(1200U, 30U);
        s_beep_until = now + 40U;
        continue;
      }

      /* On the DISPLAY page digits 1..8 jump straight to a scene. */
      if ((s_task == 0U) && (ev.code < 16U)) {
        char ch = bsp_key_char(ev.code);
        if ((ch >= '1') && (ch <= '8')) {
          app_set_task((uint8_t)(ch - '1'));
          bsp_buzzer_tone(1800U, 30U);
          s_beep_until = now + 40U;
          continue;
        }
      }
    }
    if (app_tasks[s_task].on_key != NULL) {
      app_tasks[s_task].on_key(&ev);
    }
  }

  if ((s_beep_until != 0U) && (now >= s_beep_until)) {
    s_beep_until = 0U;
    bsp_buzzer_off();
  }

  while (bsp_uart_getline(line, sizeof(line)) != 0) {
    app_handle_line(line);
  }

  if (app_tasks[s_task].update != NULL) {
    app_tasks[s_task].update(now);
  }
}

static int hex_nibble(char c)
{
  if ((c >= '0') && (c <= '9')) { return c - '0'; }
  if ((c >= 'a') && (c <= 'f')) { return c - 'a' + 10; }
  if ((c >= 'A') && (c <= 'F')) { return c - 'A' + 10; }
  return -1;
}

static void app_handle_line(char *line)
{
  char payload[BSP_UART_LINE_SIZE];
  char *cmd = line;
  uint8_t framed = 0U;

  if (line[0] == '$') {
    char *star = strrchr(line, '*');
    if ((star == NULL) || ((star - line) < 2)) {
      return;
    }
    {
      uint16_t n = (uint16_t)(star - line - 1);
      uint8_t cs;
      int hi = hex_nibble(star[1]);
      int lo = hex_nibble(star[2]);
      if ((hi < 0) || (lo < 0)) {
        return;
      }
      memcpy(payload, &line[1], n);
      payload[n] = '\0';
      cs = bsp_uart_checksum(payload, n);
      if (cs != (uint8_t)((hi << 4) | lo)) {
        bsp_uart_puts("ERR,CHECKSUM\r\n");
        return;
      }
      framed = 1U;
      cmd = payload;
    }
  }

  /* Upper-case copy of the command word for comparison. */
  {
    char up[BSP_UART_LINE_SIZE];
    uint16_t i;
    for (i = 0U; (cmd[i] != '\0') && (i < (BSP_UART_LINE_SIZE - 1U)); i++) {
      up[i] = (char)toupper((unsigned char)cmd[i]);
    }
    up[i] = '\0';

    app_tasks_on_command(cmd);

    if (strncmp(up, "TASK ", 5) == 0) {
      int n = atoi(&up[5]);
      /* scenes are numbered 1..8 on screen */
      if ((n >= 1) && (n <= (int)APP_TASK_COUNT)) {
        app_set_task((uint8_t)(n - 1));
        bsp_uart_printf("OK,TASK,%d\r\n", n);
      } else {
        bsp_uart_puts("ERR,TASK,USE 1..8\r\n");
      }
    } else if (strcmp(up, "NEXT") == 0) {
      app_set_task((uint8_t)((s_task + 1U) % APP_TASK_COUNT));
      bsp_uart_printf("OK,TASK,%u\r\n", (unsigned)(s_task + 1U));
    } else if (strcmp(up, "PREV") == 0) {
      app_set_task((uint8_t)((s_task + APP_TASK_COUNT - 1U) % APP_TASK_COUNT));
      bsp_uart_printf("OK,TASK,%u\r\n", (unsigned)(s_task + 1U));
    } else if (strcmp(up, "PING") == 0) {
      bsp_uart_send_frame("PONG");
    } else if (strncmp(up, "LED ", 4) == 0) {
      unsigned r, g, b;
      if (sscanf(&up[4], "%u %u %u", &r, &g, &b) == 3) {
        bsp_rgb_write((uint8_t)r, (uint8_t)g, (uint8_t)b);
        bsp_uart_printf("OK,LED,%u,%u,%u\r\n", r, g, b);
      }
    } else if (strncmp(up, "BUZ ", 4) == 0) {
      unsigned f, d = 50U;
      if (sscanf(&up[4], "%u %u", &f, &d) >= 1) {
        bsp_buzzer_tone((uint16_t)f, (uint8_t)d);
        bsp_uart_printf("OK,BUZ,%u\r\n", f);
      }
    } else if (strcmp(up, "ADC") == 0) {
      uint16_t mn, mx, mean, rms;
      bsp_adc_stats(&mn, &mx, &mean, &rms);
      bsp_uart_printf("ADC,%u,%u,%u,%u\r\n", mean, rms, mn, mx);
    } else if (strcmp(up, "SONAR") == 0) {
      uint16_t mm = 0U;
      if (bsp_sonar_read_mm(&mm) != 0U) {
        bsp_uart_printf("SONAR,%u\r\n", mm);
      } else {
        bsp_uart_puts("SONAR,ERR\r\n");
      }
    } else if (strcmp(up, "I2C") == 0) {
      uint8_t found[16];
      uint8_t n = bsp_i2c_scan(found, 16U);
      bsp_uart_printf("I2C,%u found\r\n", n);
      for (uint8_t k = 0U; k < n && k < 16U; k++) {
        bsp_uart_printf("  0x%02X\r\n", found[k]);
      }
    } else if (strcmp(up, "HELP") == 0) {
      bsp_uart_puts("TASK 1..8 | NEXT | PREV | PING | LED r g b | BUZ f [d] | ADC | SONAR | I2C | HELP\r\n");
    } else if (framed != 0U) {
      bsp_uart_puts("ERR,CMD\r\n");
    } else {
      /* unknown plain line: echo it so UART RX can be checked from the host */
      bsp_uart_printf("ECHO:%s\r\n", cmd);
    }
  }
}
