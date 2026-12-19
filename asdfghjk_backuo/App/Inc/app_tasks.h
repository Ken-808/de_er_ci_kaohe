//
// app_tasks.h —— 应用层任务
//

#ifndef APP_TASKS_H
#define APP_TASKS_H

/* 创建串口发送队列和 6 个应用任务（由 MX_FREERTOS_Init 调用） */
void app_rtos_init(void);

#endif /* APP_TASKS_H */
