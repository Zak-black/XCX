/**
  ******************************************************************************
  * @file    app_tasks.h
  * @brief   Demo task table for the competition board
  ******************************************************************************
  */
#ifndef __APP_TASKS_H
#define __APP_TASKS_H

#include "main.h"
#include "bsp_key.h"

#ifdef __cplusplus
extern "C" {
#endif

#define APP_TASK_COUNT 8U

typedef struct {
  const char *title;
  void (*enter)(void);
  void (*update)(uint32_t now_ms);
  void (*exit)(void);
  void (*on_key)(const bsp_key_event_t *ev);
} app_task_t;

extern const app_task_t app_tasks[APP_TASK_COUNT];

/* Global UART command entry used by the UART task page. */
void app_tasks_on_command(const char *line);
const char *app_tasks_last_command(void);

#ifdef __cplusplus
}
#endif
#endif /* __APP_TASKS_H */
