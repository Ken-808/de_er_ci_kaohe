//
// app_params.h —— 7.5 串口参数管理（USART1 命令 + EasyFlash ENV 读写 PID 参数）
//

#ifndef APP_PARAMS_H
#define APP_PARAMS_H

#include "FreeRTOS.h"
#include "queue.h"
#include "pid.h"

/* 注册要管理的 PID 参数 + 回复用的发送队列（在 app_rtos_init 里调一次） */
void app_params_init(pid_t *speed_pid, pid_t *angle_pid, QueueHandle_t tx_queue);

/* 上电：把 ENV 里存的参数读回运行时（easyflash_init 之后调） */
void app_params_load(void);

/* 串口回复一行（printf 风格；进发送队列；回复以 "OK" 开头会触发蜂鸣器提示音） */
void app_params_reply(const char *fmt, ...);

/* 处理一行串口命令（help/list/get/set/del/default）。
   默认实现在 app_params.c，是弱函数：想换命令协议，自己写同名函数（不加 __weak）即可覆盖 */
void app_cmd_handle(char *line);

#endif // APP_PARAMS_H
