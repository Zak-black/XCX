/**
  ******************************************************************************
  * @file    bsp_key.c
  * @brief   4x4 matrix keypad + KEY1/KEY2
  *
  *  Rows (driven high one by one): PB1, PB2, PB10, PB12
  *  Cols (input with pull-down)  : PA8, PB15, PB14, PB13
  *
  *        C1  C2  C3  C4
  *  R1     1   2   3   A
  *  R2     4   5   6   B
  *  R3     7   8   9   C
  *  R4     *   0   #   D
  *
  *  KEY1/KEY2 have an external 1 k pull-down, the switch connects them to 3V3,
  *  so they are active HIGH.  They are polled here together with the matrix.
  ******************************************************************************
  */

#include "bsp_key.h"
#include "bsp_system.h"
#include <string.h>

typedef struct {
  GPIO_TypeDef *port;
  uint16_t pin;
} key_gpio_t;

static const key_gpio_t s_rows[4] = {
  {ROW1_GPIO_Port, ROW1_Pin},
  {ROW2_GPIO_Port, ROW2_Pin},
  {ROW3_GPIO_Port, ROW3_Pin},
  {ROW4_GPIO_Port, ROW4_Pin},
};

static const key_gpio_t s_cols[4] = {
  {COL1_GPIO_Port, COL1_Pin},
  {COL2_GPIO_Port, COL2_Pin},
  {COL3_GPIO_Port, COL3_Pin},
  {COL4_GPIO_Port, COL4_Pin},
};

static uint32_t s_stable;
static uint8_t s_key_active_low;
static uint8_t  s_cnt[BSP_KEY_NUM];

static bsp_key_event_t s_q[BSP_KEY_NUM];
static volatile uint8_t s_q_head;
static volatile uint8_t s_q_tail;

static const char s_keymap[16] = {
  '1', '2', '3', 'A',
  '4', '5', '6', 'B',
  '7', '8', '9', 'C',
  '*', '0', '#', 'D'
};

static void key_gpio_init(void)
{
  GPIO_InitTypeDef gpio = {0};
  uint8_t i;

  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  for (i = 0U; i < 4U; i++) {
    HAL_GPIO_WritePin(s_rows[i].port, s_rows[i].pin, GPIO_PIN_RESET);
  }

  gpio.Mode = GPIO_MODE_OUTPUT_PP;
  gpio.Pull = GPIO_NOPULL;
  gpio.Speed = GPIO_SPEED_FREQ_LOW;
  for (i = 0U; i < 4U; i++) {
    gpio.Pin = s_rows[i].pin;
    HAL_GPIO_Init(s_rows[i].port, &gpio);
  }

  gpio.Mode = GPIO_MODE_INPUT;
  gpio.Pull = GPIO_PULLDOWN;
  for (i = 0U; i < 4U; i++) {
    gpio.Pin = s_cols[i].pin;
    HAL_GPIO_Init(s_cols[i].port, &gpio);
  }

  /* KEY1/KEY2 polarity auto-detect: probe the idle level without internal
     bias.  The board uses 1 k pull-down + switch to 3V3 (active high), but
     this also supports active-low revisions (1 k pull-up + switch to GND). */
  gpio.Pin = KEY1_Pin | KEY2_Pin;
  gpio.Mode = GPIO_MODE_INPUT;
  gpio.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &gpio);
  bsp_delay_us(200U);

  {
    uint8_t k1 = (HAL_GPIO_ReadPin(KEY1_GPIO_Port, KEY1_Pin) == GPIO_PIN_SET) ? 1U : 0U;
    uint8_t k2 = (HAL_GPIO_ReadPin(KEY2_GPIO_Port, KEY2_Pin) == GPIO_PIN_SET) ? 1U : 0U;
    s_key_active_low = (uint8_t)((k1 != 0U) && (k2 != 0U));
  }
  gpio.Pull = (s_key_active_low != 0U) ? GPIO_PULLUP : GPIO_PULLDOWN;
  HAL_GPIO_Init(GPIOA, &gpio);
}

void bsp_key_init(void)
{
  memset(s_cnt, 0, sizeof(s_cnt));
  s_stable = 0U;
  s_q_head = 0U;
  s_q_tail = 0U;
  key_gpio_init();
}

static uint32_t key_read_raw(void)
{
  uint32_t bits = 0U;
  uint8_t r;
  uint8_t c;

  for (r = 0U; r < 4U; r++) {
    uint8_t i;
    for (i = 0U; i < 4U; i++) {
      HAL_GPIO_WritePin(s_rows[i].port, s_rows[i].pin, GPIO_PIN_RESET);
    }
    HAL_GPIO_WritePin(s_rows[r].port, s_rows[r].pin, GPIO_PIN_SET);
    bsp_delay_us(2U);

    for (c = 0U; c < 4U; c++) {
      if (HAL_GPIO_ReadPin(s_cols[c].port, s_cols[c].pin) == GPIO_PIN_SET) {
        bits |= (1UL << (r * 4U + c));
      }
    }
  }

  for (r = 0U; r < 4U; r++) {
    HAL_GPIO_WritePin(s_rows[r].port, s_rows[r].pin, GPIO_PIN_RESET);
  }

  {
    uint8_t k1 = (HAL_GPIO_ReadPin(KEY1_GPIO_Port, KEY1_Pin) == GPIO_PIN_SET) ? 1U : 0U;
    uint8_t k2 = (HAL_GPIO_ReadPin(KEY2_GPIO_Port, KEY2_Pin) == GPIO_PIN_SET) ? 1U : 0U;
    if ((s_key_active_low != 0U) ? (k1 == 0U) : (k1 != 0U)) {
      bits |= (1UL << BSP_KEY_K1);
    }
    if ((s_key_active_low != 0U) ? (k2 == 0U) : (k2 != 0U)) {
      bits |= (1UL << BSP_KEY_K2);
    }
  }
  return bits;
}

static void key_push(uint8_t code, uint8_t pressed, uint32_t now_ms)
{
  uint8_t next = (uint8_t)((s_q_head + 1U) % BSP_KEY_NUM);

  if (next == s_q_tail) {
    /* queue full: drop the oldest */
    s_q_tail = (uint8_t)((s_q_tail + 1U) % BSP_KEY_NUM);
  }
  s_q[s_q_head].code = code;
  s_q[s_q_head].pressed = pressed;
  s_q[s_q_head].time_ms = now_ms;
  s_q_head = next;
}

void bsp_key_scan(uint32_t now_ms)
{
  uint32_t raw = key_read_raw();
  uint32_t changed = raw ^ s_stable;
  uint8_t i;

  for (i = 0U; i < BSP_KEY_NUM; i++) {
    uint32_t mask = (1UL << i);
    uint8_t pressed = ((raw & mask) != 0U) ? 1U : 0U;

    if ((changed & mask) == 0U) {
      s_cnt[i] = 0U;
      continue;
    }
    if (s_cnt[i] < 3U) {
      s_cnt[i]++;
    }
    if (s_cnt[i] >= 3U) {
      s_stable = (s_stable & ~mask) | (pressed ? mask : 0U);
      key_push(i, pressed, now_ms);
      s_cnt[i] = 0U;
    }
  }
}

uint8_t bsp_key_pop(bsp_key_event_t *ev)
{
  if ((ev == NULL) || (s_q_tail == s_q_head)) {
    return 0U;
  }
  *ev = s_q[s_q_tail];
  s_q_tail = (uint8_t)((s_q_tail + 1U) % BSP_KEY_NUM);
  return 1U;
}

uint32_t bsp_key_state(void)
{
  return s_stable;
}

uint8_t bsp_key_active_low(void)
{
  return s_key_active_low;
}

uint8_t bsp_key_down(uint8_t code)
{
  if (code >= BSP_KEY_NUM) {
    return 0U;
  }
  return ((s_stable & (1UL << code)) != 0U) ? 1U : 0U;
}

char bsp_key_char(uint8_t code)
{
  if (code < 16U) {
    return s_keymap[code];
  }
  return (code == BSP_KEY_K1) ? 'K' : 'J';
}
