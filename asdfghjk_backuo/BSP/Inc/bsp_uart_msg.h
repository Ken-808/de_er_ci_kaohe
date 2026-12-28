//
// Created by chens on 2026/11/28.
//
// 队列元素类型定义
//

#ifndef BSP_UART_MSG_H
#define BSP_UART_MSG_H

#include <stdint.h>             /* uint8_t / uint16_t */
#include "bsp_config.h"         /* UART1_TX_SIZE */

typedef struct
{
    uint8_t  data[UART1_TX_SIZE];   /* 数据内容，大小跟 UART1_TX_SIZE 走 */
    uint16_t len;                   /* 实际长度（sprintf 的返回值） */
} usart_tx_t;

extern usart_tx_t usart_tx;
#endif //BSP_UART_MSG_H