/**
  ******************************************************************************
  * @file    app_main.h
  * @brief   Application entry points used from Core/Src/main.c
  ******************************************************************************
  */
#ifndef __APP_MAIN_H
#define __APP_MAIN_H

#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Called in USER CODE BEGIN SysInit (before MX_xxx_Init). */
void app_early_init(void);

/* Called in USER CODE BEGIN 2. */
void app_init(void);

/* Called in the main while(1). */
void app_loop(void);

/* Switch to task 0..7 (also reachable over UART: "TASK n"). */
void app_set_task(uint8_t index);
uint8_t app_get_task(void);

#ifdef __cplusplus
}
#endif
#endif /* __APP_MAIN_H */
