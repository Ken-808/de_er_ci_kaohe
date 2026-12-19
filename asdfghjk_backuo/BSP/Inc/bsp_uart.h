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

#endif //BSP_UART_H
