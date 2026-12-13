//
// Created by chens on 2026/11/28.
//

#ifndef REAL_ONE_FOR_TEST2_USART1_DATA_WRITING_H
#define REAL_ONE_FOR_TEST2_USART1_DATA_WRITING_H
#include "dma.h"
#include "DuiLie_struct_version.h"
#include "fdcan.h"
#include "FreeRTOS.h"
#include "T_or_R_DMA.h"
#include "usart.h"

#include "task.h"
#include "main.h"

#include "cmsis_os2.h"
#include "queue.h"

/* 从发送队列取一帧，拷进缓冲区，用 DMA 发出去(要发什么全往里写) */
BaseType_t writingdma(QueueHandle_t usart_tx_t_queue, uint8_t *buf);

#endif //REAL_ONE_FOR_TEST2_USART1_DATA_WRITING_H
