//
// Created by chens on 2026/11/28.
//
// 队列元素类型定义
//

#ifndef REAL_ONE_FOR_TEST2_DUILIE_STRUCT_VERSION_H
#define REAL_ONE_FOR_TEST2_DUILIE_STRUCT_VERSION_H

#include <stdint.h>             /* uint8_t / uint16_t */

typedef struct
{
    uint8_t  data[32];          /* 数据内容，最多 32 字节 */
    uint16_t len;               /* 实际长度（sprintf 的返回值） */
} usart_tx_t;

extern usart_tx_t usart_tx;
#endif //REAL_ONE_FOR_TEST2_DUILIE_STRUCT_VERSION_H