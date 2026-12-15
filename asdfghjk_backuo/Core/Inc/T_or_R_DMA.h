//
// Created by chens on 2026/11/28.
//
// 这里只放【声明】(extern)，真正的定义在 T_or_R_DMA.c
// 因为头文件会被多个 .c 包含，定义写在这里会报 multiple definition
//

#ifndef REAL_ONE_FOR_TEST2_T_OR_R_DMA_H
#define REAL_ONE_FOR_TEST2_T_OR_R_DMA_H

#include <stdint.h>
#include "config.h"     /* UART1_RX_SIZE / UART1_TX_SIZE 在 config.h */

#define SPI6_TX_SIZE    9      /* WS2812 一帧 9 字节（焊死在灯上，不改） */


extern uint8_t uart1_rx_buf[UART1_RX_SIZE];     /* RAM_D1，USART1 DMA 接收 */
extern uint8_t uart1_tx_buf[UART1_TX_SIZE];     /* RAM_D1，USART1 DMA 发送 */
extern uint8_t spi6_tx_buf[SPI6_TX_SIZE];       /* RAM_D3，SPI6 BDMA 发送 */

#endif //REAL_ONE_FOR_TEST2_T_OR_R_DMA_H