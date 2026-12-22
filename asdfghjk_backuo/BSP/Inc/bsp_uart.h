//
// Created by chens on 2026/11/28.
//

#ifndef BSP_UART_H
#define BSP_UART_H
#include "dma.h"
#include "bsp_uart_msg.h"
#include "fdcan.h"
#include "FreeRTOS.h"
#include "bsp_dma.h"
#include "usart.h"

#include "task.h"
#include "main.h"

#include "cmsis_os2.h"
#include "queue.h"

/* 从发送队列取一帧，拷进缓冲区，用 DMA 发出去(要发什么全往里写) */
BaseType_t writingdma(QueueHandle_t usart_tx_t_queue, uint8_t *buf);

/* ==================== USART1 接收（照搬 F103 的 HuanChongQu） ==================== */
extern uint8_t receive[8];          /* 收到的字节，'!' 结尾 */
extern volatile uint8_t which;      /* 写到第几个字节 */
extern volatile uint8_t done;       /* 1 = 收到一帧完整的 */
extern int shuzi;                   /* atoi(receive+2) 出来的数 */

void bsp_uart_init(void);           /* 启动 USART1 接收（main 里调一次） */

#endif //BSP_UART_H
