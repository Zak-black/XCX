/**
  ******************************************************************************
  * @file    app_tasks.c
  * @brief   Eight demo scenes for the 2026 SAST learning board
  *
  *  1 DISPLAY   TFT + fonts + shapes
  *  2 KEYPAD    4x4 matrix + KEY1/KEY2
  *  3 RGB/LED   TIM2 PWM colour mixing, on-board LEDs
  *  4 BUZZER    TIM9 PWM tones and a melody
  *  5 TIMER     TIM3 PWM output, TIM4 input capture (jumper PB5 -> PB8)
  *  6 UART      framed commands over USART1
  *  7 ADC       PWM-DAC + RC filter + ADC1 + DMA (DC / AC measurement)
  *  8 SONAR     HC-SR04 and I2C ultrasonic sensors
  ******************************************************************************
  */

#include "app_tasks.h"
#include "bsp_tft.h"
#include "bsp_led.h"
#include "bsp_buzzer.h"
#include "bsp_key.h"
#include "bsp_timer.h"
#include "bsp_adc.h"
#include "bsp_sonar.h"
#include "bsp_uart.h"
#include "bsp_i2c.h"
#include "bsp_system.h"
#include <stdio.h>
#include <string.h>

#define BG ST7735_BLACK
#define TXT ST7735_WHITE
#define LBL ST7735_CYAN
#define VAL ST7735_YELLOW
#define OKC ST7735_GREEN
#define ERC ST7735_RED

static char s_last_cmd[40] = "NONE";

void app_tasks_on_command(const char *line)
{
  if (line != NULL) {
    (void)snprintf(s_last_cmd, sizeof(s_last_cmd), "%s", line);
  }
}

const char *app_tasks_last_command(void)
{
  return s_last_cmd;
}

/* ------------------------------------------------------------------------- */
/* 1 DISPLAY                                                                  */
/* ------------------------------------------------------------------------- */
static int16_t s_box_x;

static uint16_t s_t1_img[16 * 16];

static void t1_enter(void)
{
  static const uint16_t bars[8] = {
    ST7735_RED, ST7735_GREEN, ST7735_BLUE, ST7735_YELLOW,
    ST7735_CYAN, ST7735_MAGENTA, ST7735_WHITE, ST7735_ORANGE
  };
  uint8_t i;

  bsp_tft_header("1 DISPLAY");
  bsp_tft_content_clear();
  bsp_tft_footer("1-8 JUMP  K1/* NEXT");

  for (i = 0U; i < 8U; i++) {
    st7735_fill_rect((int16_t)(i * 16U), 18, 16, 10, bars[i]);
  }
  st7735_draw_string(4, 32, "6x12 abcXYZ", TXT, BG, 12);
  st7735_draw_string(4, 46, "8x16 HELLO", VAL, BG, 16);
  st7735_draw_string(4, 68, "12x24", LBL, BG, 24);
  st7735_draw_rect(4, 100, 40, 24, OKC);
  st7735_draw_circle(96, 112, 12, ST7735_MAGENTA);

  /* 16x16 RGB565 image demo */
  for (uint8_t yy = 0U; yy < 16U; yy++) {
    for (uint8_t xx = 0U; xx < 16U; xx++) {
      s_t1_img[yy * 16U + xx] = ST7735_RGB565((uint8_t)(xx * 16U), (uint8_t)(yy * 16U), 128U);
    }
  }
  st7735_draw_image(108, 60, 16, 16, s_t1_img);
  st7735_draw_line(4, 138, 124, 138, ST7735_BLUE);

  s_box_x = 2;
}

static void t1_update(uint32_t now_ms)
{
  static uint32_t last;
  int16_t old = s_box_x;

  if ((now_ms - last) < 70U) {
    return;
  }
  last = now_ms;

  st7735_fill_rect(old, 128, 8, 8, BG);
  s_box_x = (int16_t)((s_box_x + 6) % 118);
  st7735_fill_rect(s_box_x, 128, 8, 8, ST7735_WHITE);
}

/* ------------------------------------------------------------------------- */
/* 2 KEYPAD                                                                   */
/* ------------------------------------------------------------------------- */
#define KP_X0 12
#define KP_Y0 28
#define KP_CELL 25

static uint8_t s_kp_last = 0xFFU;
static uint32_t s_kp_count;
static uint32_t s_kp_beep_until;
static uint32_t s_kp_draw_state;

static void kp_draw_key(uint8_t idx, uint8_t pressed)
{
  uint8_t r = (uint8_t)(idx / 4U);
  uint8_t c = (uint8_t)(idx % 4U);
  int16_t x = (int16_t)(KP_X0 + c * KP_CELL);
  int16_t y = (int16_t)(KP_Y0 + r * KP_CELL);
  uint16_t bgc = (pressed != 0U) ? ST7735_RED : ST7735_DGRAY;
  char ch = bsp_key_char(idx);

  st7735_fill_rect(x, y, 23, 23, bgc);
  st7735_draw_char((int16_t)(x + 8), (int16_t)(y + 6), ch, TXT, bgc, 12);
}

static void t2_enter(void)
{
  uint8_t i;
  char title[20];

  (void)snprintf(title, sizeof(title), "2 KEYPAD %s", bsp_key_active_low() ? "AL" : "AH");
  bsp_tft_header(title);
  bsp_tft_content_clear();
  bsp_tft_footer("K1/* NEXT K2/# PREV");
  for (i = 0U; i < 16U; i++) {
    kp_draw_key(i, 0U);
  }
  s_kp_draw_state = 0U;
  s_kp_last = 0xFFU;
  s_kp_count = 0U;
  st7735_draw_string(4, 132, "KEY: --", TXT, BG, 12);
}

static void t2_update(uint32_t now_ms)
{
  static uint32_t last;
  uint32_t st;
  uint8_t i;
  char buf[24];

  if ((now_ms - last) < 40U) {
    return;
  }
  last = now_ms;

  if ((s_kp_beep_until != 0U) && (now_ms >= s_kp_beep_until)) {
    s_kp_beep_until = 0U;
    bsp_buzzer_off();
  }

  st = bsp_key_state();
  for (i = 0U; i < 16U; i++) {
    uint8_t pressed = (uint8_t)((st & (1UL << i)) != 0U);
    uint8_t before = (uint8_t)((s_kp_draw_state & (1UL << i)) != 0U);
    if (pressed != before) {
      kp_draw_key(i, pressed);
    }
  }
  s_kp_draw_state = st;

  if (s_kp_last != 0xFFU) {
    (void)snprintf(buf, sizeof(buf), "KEY: %c #%lu", bsp_key_char(s_kp_last),
                   (unsigned long)s_kp_count);
    st7735_draw_string(4, 132, buf, VAL, BG, 12);
  }
  st7735_draw_string(92, 132, bsp_key_down(BSP_KEY_K1) ? "K1*" : "K1 ",
                     bsp_key_down(BSP_KEY_K1) ? OKC : ST7735_GRAY, BG, 12);
  st7735_draw_string(110, 132, bsp_key_down(BSP_KEY_K2) ? "K2*" : "K2 ",
                     bsp_key_down(BSP_KEY_K2) ? OKC : ST7735_GRAY, BG, 12);
}

static void t2_exit(void)
{
  bsp_buzzer_off();
}

static void t2_on_key(const bsp_key_event_t *ev)
{
  if ((ev->pressed != 0U) && (ev->code < 16U)) {
    s_kp_last = ev->code;
    s_kp_count++;
    bsp_buzzer_tone(1200U, 40U);
    s_kp_beep_until = bsp_millis() + 30U;
  }
}

/* ------------------------------------------------------------------------- */
/* 3 RGB / LED                                                                */
/* ------------------------------------------------------------------------- */
typedef struct { uint8_t r, g, b; } rgb_t;

static const rgb_t s_palette[7] = {
  {255, 0, 0}, {0, 255, 0}, {0, 0, 255}, {255, 255, 0},
  {0, 255, 255}, {255, 0, 255}, {255, 255, 255}
};

static uint8_t s_rgb_auto = 1U;
static uint8_t s_rgb_idx;
static uint8_t s_rgb_step;
static uint8_t s_rgb_r, s_rgb_g, s_rgb_b;

static void t3_apply(uint8_t r, uint8_t g, uint8_t b)
{
  s_rgb_r = r; s_rgb_g = g; s_rgb_b = b;
  bsp_rgb_write(r, g, b);
}

static void t3_draw(void)
{
  char buf[28];

  st7735_fill_rect(44, 22, 40, 40, ST7735_RGB565(s_rgb_r, s_rgb_g, s_rgb_b));
  st7735_draw_rect(44, 22, 40, 40, ST7735_WHITE);

  st7735_draw_string(4, 72, "R", ST7735_RED, BG, 12);
  st7735_draw_string(4, 88, "G", ST7735_GREEN, BG, 12);
  st7735_draw_string(4, 104, "B", ST7735_BLUE, BG, 12);

  st7735_fill_rect(20, 73, 100, 9, ST7735_BLACK);
  st7735_fill_rect(20, 73, (int16_t)((uint16_t)s_rgb_r * 100U / 255U), 9, ST7735_RED);
  st7735_fill_rect(20, 89, 100, 9, ST7735_BLACK);
  st7735_fill_rect(20, 89, (int16_t)((uint16_t)s_rgb_g * 100U / 255U), 9, ST7735_GREEN);
  st7735_fill_rect(20, 105, 100, 9, ST7735_BLACK);
  st7735_fill_rect(20, 105, (int16_t)((uint16_t)s_rgb_b * 100U / 255U), 9, ST7735_BLUE);

  (void)snprintf(buf, sizeof(buf), "R%3u G%3u B%3u", s_rgb_r, s_rgb_g, s_rgb_b);
  st7735_draw_string(4, 120, buf, VAL, BG, 12);
  st7735_draw_string(4, 134, s_rgb_auto ? "MODE: AUTO" : "MODE: HOLD",
                     s_rgb_auto ? OKC : ST7735_ORANGE, BG, 12);
}

static void t3_enter(void)
{
  bsp_tft_header("3 RGB LED");
  bsp_tft_content_clear();
  bsp_tft_footer("A AUTO  1-7 COLOR");
  s_rgb_auto = 1U;
  s_rgb_idx = 0U;
  s_rgb_step = 0U;
  t3_apply(255, 0, 0);
  t3_draw();
}

static void t3_update(uint32_t now_ms)
{
  static uint32_t last;
  static uint32_t led_last;
  uint8_t step;

  if (s_rgb_auto != 0U) {
    if ((now_ms - last) >= 40U) {
      const rgb_t *a = &s_palette[s_rgb_idx % 7U];
      const rgb_t *b = &s_palette[(s_rgb_idx + 1U) % 7U];
      last = now_ms;
      step = s_rgb_step;
      t3_apply((uint8_t)(a->r + ((int)b->r - (int)a->r) * step / 24),
               (uint8_t)(a->g + ((int)b->g - (int)a->g) * step / 24),
               (uint8_t)(a->b + ((int)b->b - (int)a->b) * step / 24));
      s_rgb_step++;
      if (s_rgb_step >= 24U) {
        s_rgb_step = 0U;
        s_rgb_idx = (uint8_t)((s_rgb_idx + 1U) % 7U);
      }
      t3_draw();
    }
  }

  if ((now_ms - led_last) >= 250U) {
    led_last = now_ms;
    bsp_led_toggle(BSP_LED1);
    bsp_led_toggle(BSP_LED2);
  }
}

static void t3_exit(void)
{
  bsp_rgb_off();
  bsp_led_set(BSP_LED1, 0U);
  bsp_led_set(BSP_LED2, 0U);
}

static void t3_on_key(const bsp_key_event_t *ev)
{
  char ch;

  if (ev->pressed == 0U) {
    return;
  }
  ch = bsp_key_char(ev->code);
  if ((ch >= '1') && (ch <= '7')) {
    const rgb_t *c = &s_palette[ch - '1'];
    s_rgb_auto = 0U;
    t3_apply(c->r, c->g, c->b);
    t3_draw();
  } else if (ch == '0') {
    s_rgb_auto = 0U;
    bsp_rgb_off();
    s_rgb_r = s_rgb_g = s_rgb_b = 0U;
    t3_draw();
  } else if (ch == 'A') {
    s_rgb_auto = (uint8_t)(s_rgb_auto == 0U);
    t3_draw();
  }
}

/* ------------------------------------------------------------------------- */
/* 4 BUZZER                                                                   */
/* ------------------------------------------------------------------------- */
typedef struct { uint8_t note; uint16_t ms; } note_t;

static const note_t s_melody[] = {
  {1, 200}, {2, 200}, {3, 200}, {4, 250}, {5, 250}, {6, 250}, {7, 300}, {0, 150},
  {7, 200}, {6, 200}, {5, 200}, {4, 250}, {3, 250}, {2, 250}, {1, 400}, {0, 400}
};

static uint8_t s_bz_playing;
static uint8_t s_bz_note_idx;
static uint32_t s_bz_note_start;
static uint8_t s_bz_manual;

static void t4_draw(void)
{
  static const char *names[7] = {"Do", "Re", "Mi", "Fa", "So", "La", "Si"};
  uint8_t i;

  st7735_draw_string(4, 20, "PWM 1MHz 50%", LBL, BG, 12);

  for (i = 0U; i < 7U; i++) {
    uint16_t bgc = (s_bz_manual == (uint8_t)(i + 1U)) ? ST7735_GREEN : ST7735_DGRAY;
    st7735_fill_rect((int16_t)(4 + i * 17), 92, 15, 25, bgc);
    st7735_draw_string((int16_t)(5 + i * 17), 100, names[i], (bgc == ST7735_GREEN) ? BG : TXT, bgc, 12);
    st7735_draw_char((int16_t)(9 + i * 17), 76, (char)('1' + i), TXT, BG, 12);
  }

  st7735_draw_string(4, 122, s_bz_playing ? "MELODY: PLAY" : "MELODY: STOP",
                     s_bz_playing ? OKC : ST7735_GRAY, BG, 12);
}

static void t4_enter(void)
{
  bsp_tft_header("4 BUZZER");
  bsp_tft_content_clear();
  bsp_tft_footer("A MELODY 1-7 NOTE");
  s_bz_playing = 0U;
  s_bz_manual = 0U;
  bsp_buzzer_off();
  t4_draw();
  st7735_draw_string(4, 36, "FREQ: ---- Hz", VAL, BG, 12);
}

static void t4_update(uint32_t now_ms)
{
  static uint32_t last;
  char buf[26];

  if (s_bz_playing != 0U) {
    if ((now_ms - s_bz_note_start) >= s_melody[s_bz_note_idx].ms) {
      s_bz_note_start = now_ms;
      s_bz_note_idx++;
      if (s_bz_note_idx >= (uint8_t)(sizeof(s_melody) / sizeof(s_melody[0]))) {
        s_bz_note_idx = 0U;
      }
      bsp_buzzer_note(s_melody[s_bz_note_idx].note);
    }
  }

  if ((now_ms - last) < 150U) {
    return;
  }
  last = now_ms;
  (void)snprintf(buf, sizeof(buf), "FREQ: %4u Hz", bsp_buzzer_get_freq());
  st7735_draw_string(4, 36, buf, VAL, BG, 12);
  st7735_draw_string(4, 54, s_bz_playing ? "NOTE: MELODY" : "NOTE: MANUAL", LBL, BG, 12);
}

static void t4_exit(void)
{
  bsp_buzzer_off();
}

static void t4_on_key(const bsp_key_event_t *ev)
{
  char ch;

  if (ev->pressed == 0U) {
    return;
  }
  ch = bsp_key_char(ev->code);
  if ((ch >= '1') && (ch <= '7')) {
    s_bz_playing = 0U;
    s_bz_manual = (uint8_t)(ch - '0');
    bsp_buzzer_note(s_bz_manual);
  } else if (ch == '0') {
    s_bz_playing = 0U;
    s_bz_manual = 0U;
    bsp_buzzer_off();
  } else if (ch == 'A') {
    s_bz_playing = (uint8_t)(s_bz_playing == 0U);
    s_bz_note_idx = 0U;
    s_bz_note_start = bsp_millis();
    s_bz_manual = 0U;
    if (s_bz_playing == 0U) {
      bsp_buzzer_off();
    }
  }
  t4_draw();
}

/* ------------------------------------------------------------------------- */
/* 5 TIMER                                                                    */
/* ------------------------------------------------------------------------- */
static const uint32_t s_pwm_freq[8] = {50U, 100U, 200U, 500U, 1000U, 2000U, 5000U, 10000U};
static const uint16_t s_pwm_duty[5] = {10U, 25U, 50U, 75U, 90U};
static uint8_t s_tm_fi = 2U;
static uint8_t s_tm_di = 2U;
static uint8_t s_tm_meas = 1U;

static void t5_draw(void)
{
  char buf[28];

  st7735_draw_string(4, 18, "PWM OUT  PB5", LBL, BG, 12);
  (void)snprintf(buf, sizeof(buf), "%5lu Hz  %3u%%", (unsigned long)s_pwm_freq[s_tm_fi], s_pwm_duty[s_tm_di]);
  st7735_draw_string(4, 32, buf, VAL, BG, 16);

  st7735_draw_string(4, 54, "IC IN    PB8", LBL, BG, 12);
  st7735_draw_string(4, 68, "JMP PB5 -> PB8", ST7735_GRAY, BG, 12);

  st7735_draw_string(4, 122, s_tm_meas ? "CAPTURE: ON" : "CAPTURE: OFF",
                     s_tm_meas ? OKC : ST7735_GRAY, BG, 12);
  st7735_draw_string(4, 134, "A:FREQ B:DUTY C:ON", ST7735_CYAN, BG, 12);
}

static void t5_enter(void)
{
  bsp_tft_header("5 TIMER");
  bsp_tft_content_clear();
  bsp_tft_footer("A FREQ  B DUTY  C CAP");
  s_tm_fi = 2U;
  s_tm_di = 2U;
  s_tm_meas = 1U;
  bsp_timer_pwm(s_pwm_freq[s_tm_fi], (uint16_t)(s_pwm_duty[s_tm_di] * 10U));
  bsp_timer_ic_start();
  t5_draw();
  st7735_draw_string(4, 88, "MEAS: --- Hz", VAL, BG, 12);
  st7735_draw_string(4, 104, "DUTY: --- %", VAL, BG, 12);
}

static void t5_update(uint32_t now_ms)
{
  static uint32_t last;
  uint32_t f = 0U;
  uint16_t d = 0U;
  char buf[26];

  if ((now_ms - last) < 200U) {
    return;
  }
  last = now_ms;

  if (s_tm_meas != 0U) {
    if (bsp_timer_ic_read(&f, &d) != 0U) {
      (void)snprintf(buf, sizeof(buf), "MEAS: %5lu Hz", (unsigned long)f);
      st7735_draw_string(4, 88, buf, VAL, BG, 12);
      (void)snprintf(buf, sizeof(buf), "DUTY: %3u %%", (unsigned)d / 10U);
      st7735_draw_string(4, 104, buf, VAL, BG, 12);
    } else {
      st7735_draw_string(4, 88, "MEAS: --- Hz", VAL, BG, 12);
      st7735_draw_string(4, 104, "DUTY: --- %", VAL, BG, 12);
    }
  }
}

static void t5_exit(void)
{
  bsp_timer_pwm_off();
  bsp_timer_ic_stop();
}

static void t5_on_key(const bsp_key_event_t *ev)
{
  char ch;

  if (ev->pressed == 0U) {
    return;
  }
  ch = bsp_key_char(ev->code);
  if (ch == 'A') {
    s_tm_fi = (uint8_t)((s_tm_fi + 1U) % 8U);
    bsp_timer_pwm(s_pwm_freq[s_tm_fi], (uint16_t)(s_pwm_duty[s_tm_di] * 10U));
    t5_draw();
  } else if (ch == 'B') {
    s_tm_di = (uint8_t)((s_tm_di + 1U) % 5U);
    bsp_timer_pwm(s_pwm_freq[s_tm_fi], (uint16_t)(s_pwm_duty[s_tm_di] * 10U));
    t5_draw();
  } else if (ch == 'C') {
    s_tm_meas = (uint8_t)(s_tm_meas == 0U);
    if (s_tm_meas != 0U) {
      bsp_timer_ic_start();
    } else {
      bsp_timer_ic_stop();
    }
    t5_draw();
  }
}

/* ------------------------------------------------------------------------- */
/* 6 UART                                                                     */
/* ------------------------------------------------------------------------- */
static void t6_enter(void)
{
  bsp_uart_puts("\r\n[UART PAGE] alive, type PING\r\n");
  bsp_tft_header("6 UART");
  bsp_tft_content_clear();
  bsp_tft_footer("A PING  B STATUS");
  st7735_draw_string(4, 20, "USART1 115200 8N1", LBL, BG, 12);
  st7735_draw_string(4, 34, "PA9=TX  PA10=RX", VAL, BG, 12);
  st7735_draw_string(4, 52, "CMDS:", ST7735_GRAY, BG, 12);
  st7735_draw_string(4, 64, "TASK n / LED r g b", TXT, BG, 12);
  st7735_draw_string(4, 78, "BUZ f / ADC / SONAR", TXT, BG, 12);
  st7735_draw_string(4, 96, "LAST:", LBL, BG, 12);
  st7735_draw_string(4, 110, "NONE", VAL, BG, 12);
}

static void t6_update(uint32_t now_ms)
{
  static uint32_t last;
  char buf[24];

  if ((now_ms - last) < 150U) {
    return;
  }
  last = now_ms;
  (void)snprintf(buf, sizeof(buf), "%.18s", s_last_cmd);
  st7735_fill_rect(0, 110, ST7735_WIDTH, 14, BG);
  st7735_draw_string(4, 110, buf, VAL, BG, 12);
  (void)snprintf(buf, sizeof(buf), "RX %lu  TX %lu",
                 (unsigned long)bsp_uart_rx_bytes(), (unsigned long)bsp_uart_tx_bytes());
  st7735_draw_string(4, 130, buf, ST7735_GRAY, BG, 12);
}

static void t6_on_key(const bsp_key_event_t *ev)
{
  char ch;

  if (ev->pressed == 0U) {
    return;
  }
  ch = bsp_key_char(ev->code);
  if (ch == 'A') {
    bsp_uart_send_frame("PING");
    app_tasks_on_command("TX: PING");
  } else if (ch == 'B') {
    bsp_uart_send_frame("STATUS,OK");
    app_tasks_on_command("TX: STATUS,OK");
  }
}

/* ------------------------------------------------------------------------- */
/* 7 ADC                                                                      */
/* ------------------------------------------------------------------------- */
static uint8_t s_ad_mode;   /* 0 = DC, 1 = square */
static uint8_t s_ad_rate_idx;
static uint8_t s_ad_run = 1U;
static uint16_t s_ad_min, s_ad_max, s_ad_mean, s_ad_rms;
static const uint32_t s_ad_rates[3] = {5000U, 10000U, 20000U};

static void t7_draw_wave(void)
{
  const uint16_t *buf = bsp_adc_buffer();
  int16_t x0 = 8;
  int16_t y0 = 96;
  int16_t h = 34;
  uint8_t i;

  st7735_fill_rect(x0, y0, 112, h, BG);
  st7735_draw_rect(x0, y0, 112, h, ST7735_DGRAY);

  for (i = 0U; i < 56U; i++) {
    uint16_t v = buf[(uint16_t)i * (BSP_ADC_LEN / 56U)];
    int16_t y = (int16_t)(y0 + h - 1 - (int16_t)(((uint32_t)v * (uint32_t)(h - 2)) / 4095U));
    st7735_draw_vline((int16_t)(x0 + 1 + i * 2), y, (int16_t)(y0 + h - 1 - y + 1), ST7735_GREEN);
  }
}

static void t7_apply(void)
{
  bsp_timer_sig_off();
  if (s_ad_mode == 0U) {
    bsp_timer_sig_dc(500U);
  } else {
    /* one full square-wave period per 512-sample block */
    uint32_t tone = bsp_timer_carrier() / BSP_ADC_LEN;
    bsp_timer_sig_square((tone < 1U) ? 1U : tone);
  }
}

static void t7_draw(void)
{
  char buf[28];

  st7735_draw_string(4, 18, s_ad_mode ? "AC  SQUARE 25Hz" : "DC  50% PWM", LBL, BG, 12);
  (void)snprintf(buf, sizeof(buf), "Fs: %2lu kHz", (unsigned long)(s_ad_rates[s_ad_rate_idx] / 1000U));
  st7735_draw_string(4, 32, buf, VAL, BG, 12);
  (void)snprintf(buf, sizeof(buf), "MEAN %4u mV", s_ad_mean);
  st7735_draw_string(4, 48, buf, VAL, BG, 12);
  (void)snprintf(buf, sizeof(buf), "RMS  %4u mV", s_ad_rms);
  st7735_draw_string(4, 62, buf, VAL, BG, 12);
  (void)snprintf(buf, sizeof(buf), "MIN %4u MAX %4u", s_ad_min, s_ad_max);
  st7735_draw_string(4, 76, buf, ST7735_CYAN, BG, 12);
  st7735_draw_string(4, 132, s_ad_run ? "RUN  A:MODE B:Fs C" : "STOP C:RUN",
                     s_ad_run ? OKC : ERC, BG, 12);
}

static void t7_enter(void)
{
  bsp_tft_header("7 ADC");
  bsp_tft_content_clear();
  bsp_tft_footer("A MODE  B Fs  C RUN");
  s_ad_mode = 0U;
  s_ad_rate_idx = 1U;
  s_ad_run = 1U;
  s_ad_min = s_ad_max = s_ad_mean = s_ad_rms = 0U;
  (void)bsp_adc_start(s_ad_rates[s_ad_rate_idx]);
  t7_apply();
  t7_draw();
}

static void t7_update(uint32_t now_ms)
{
  static uint32_t last;
  static uint32_t start_ms;

  if ((now_ms - last) < 250U) {
    return;
  }
  last = now_ms;

  if (s_ad_run == 0U) {
    return;
  }
  if (start_ms == 0U) {
    start_ms = now_ms;
  }
  if ((bsp_adc_ready() == 0U) && ((now_ms - start_ms) > 1000U)) {
    /* trigger safety net: restart a capture that never completed */
    (void)bsp_adc_start(s_ad_rates[s_ad_rate_idx]);
    t7_apply();
    start_ms = now_ms;
  }
  if (bsp_adc_ready() != 0U) {
    start_ms = now_ms;
    bsp_adc_stats(&s_ad_min, &s_ad_max, &s_ad_mean, &s_ad_rms);
    bsp_adc_stop();
    t7_draw_wave();
    t7_draw();
    (void)bsp_adc_start(s_ad_rates[s_ad_rate_idx]);
    t7_apply();
  }
}

static void t7_exit(void)
{
  bsp_adc_stop();
  bsp_timer_sig_off();
}

static void t7_on_key(const bsp_key_event_t *ev)
{
  char ch;

  if (ev->pressed == 0U) {
    return;
  }
  ch = bsp_key_char(ev->code);
  if (ch == 'A') {
    s_ad_mode = (uint8_t)(s_ad_mode == 0U);
    t7_apply();
    t7_draw();
  } else if (ch == 'B') {
    s_ad_rate_idx = (uint8_t)((s_ad_rate_idx + 1U) % 3U);
    (void)bsp_adc_start(s_ad_rates[s_ad_rate_idx]);
    t7_apply();
    t7_draw();
  } else if (ch == 'C') {
    s_ad_run = (uint8_t)(s_ad_run == 0U);
    if (s_ad_run != 0U) {
      (void)bsp_adc_start(s_ad_rates[s_ad_rate_idx]);
      t7_apply();
    } else {
      bsp_adc_stop();
      bsp_timer_sig_off();
    }
    t7_draw();
  }
}

/* ------------------------------------------------------------------------- */
/* 8 SONAR                                                                    */
/* ------------------------------------------------------------------------- */
static sonar_src_t s_sn_src;
static uint16_t s_sn_last_mm;
static uint16_t s_sn_min_mm = 0xFFFFU;
static uint16_t s_sn_max_mm;

static void t8_draw(void)
{
  char buf[26];
  uint16_t bar;

  st7735_draw_string(4, 18, bsp_sonar_name(s_sn_src), LBL, BG, 12);

  if (s_sn_last_mm == 0U) {
    st7735_draw_string(4, 34, "----.- cm", ST7735_GRAY, BG, 24);
  } else {
    (void)snprintf(buf, sizeof(buf), "%u.%u cm", s_sn_last_mm / 10U, s_sn_last_mm % 10U);
    st7735_draw_string(4, 34, buf, VAL, BG, 24);
  }
  (void)snprintf(buf, sizeof(buf), "%4u mm", s_sn_last_mm);
  st7735_draw_string(4, 62, buf, TXT, BG, 12);

  st7735_draw_rect(6, 82, 116, 12, ST7735_DGRAY);
  bar = (uint16_t)((s_sn_last_mm > 2000U) ? 114U : (s_sn_last_mm * 114U / 2000U));
  st7735_fill_rect(7, 83, (int16_t)bar, 10, ST7735_GREEN);

  (void)snprintf(buf, sizeof(buf), "MIN %u mm", s_sn_min_mm == 0xFFFFU ? 0U : s_sn_min_mm);
  st7735_draw_string(4, 100, buf, ST7735_CYAN, BG, 12);
  (void)snprintf(buf, sizeof(buf), "MAX %u mm", s_sn_max_mm);
  st7735_draw_string(4, 114, buf, ST7735_CYAN, BG, 12);
  st7735_draw_string(4, 132, "A: SENSOR SOURCE", ST7735_GRAY, BG, 12);
}

static void t8_enter(void)
{
  bsp_tft_header("8 SONAR");
  bsp_tft_content_clear();
  bsp_tft_footer("A SRC  K1/K2 TASK");
  s_sn_src = bsp_sonar_detect();
  s_sn_last_mm = 0U;
  s_sn_min_mm = 0xFFFFU;
  s_sn_max_mm = 0U;
  t8_draw();
}

static void t8_update(uint32_t now_ms)
{
  static uint32_t last;
  uint16_t mm = 0U;

  if ((now_ms - last) < 150U) {
    return;
  }
  last = now_ms;

  if (bsp_sonar_read_mm(&mm) != 0U) {
    s_sn_last_mm = mm;
    if (mm < s_sn_min_mm) { s_sn_min_mm = mm; }
    if (mm > s_sn_max_mm) { s_sn_max_mm = mm; }
  } else {
    s_sn_last_mm = 0U;
  }
  t8_draw();
}

static void t8_on_key(const bsp_key_event_t *ev)
{
  if (ev->pressed == 0U) {
    return;
  }
  if (bsp_key_char(ev->code) == 'A') {
    if (s_sn_src == SONAR_SRC_HCSR04) {
      s_sn_src = SONAR_SRC_SRF02;
    } else if (s_sn_src == SONAR_SRC_SRF02) {
      s_sn_src = SONAR_SRC_RCWL1601;
    } else {
      s_sn_src = SONAR_SRC_HCSR04;
    }
    (void)bsp_sonar_set_source(s_sn_src);
    s_sn_min_mm = 0xFFFFU;
    s_sn_max_mm = 0U;
    t8_draw();
  }
}

/* ------------------------------------------------------------------------- */
/* table                                                                      */
/* ------------------------------------------------------------------------- */
const app_task_t app_tasks[APP_TASK_COUNT] = {
  {"1 DISPLAY", t1_enter, t1_update, NULL, NULL},
  {"2 KEYPAD",  t2_enter, t2_update, t2_exit, t2_on_key},
  {"3 RGB LED", t3_enter, t3_update, t3_exit, t3_on_key},
  {"4 BUZZER",  t4_enter, t4_update, t4_exit, t4_on_key},
  {"5 TIMER",   t5_enter, t5_update, t5_exit, t5_on_key},
  {"6 UART",    t6_enter, t6_update, NULL, t6_on_key},
  {"7 ADC",     t7_enter, t7_update, t7_exit, t7_on_key},
  {"8 SONAR",   t8_enter, t8_update, NULL, t8_on_key},
};
