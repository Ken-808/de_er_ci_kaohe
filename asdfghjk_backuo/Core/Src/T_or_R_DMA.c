//
// Created by chens on 2026/11/28.
//
// DMA 缓冲区的【定义】，只在这里写一次
//

#include "T_or_R_DMA.h"

/* DMA1/DMA2 能访问 RAM_D1 (0x24000000) */
__attribute__((section(".dma_buffers"), aligned(32)))
uint8_t uart1_rx_buf[UART1_RX_SIZE];

__attribute__((section(".dma_buffers"), aligned(32)))
uint8_t uart1_tx_buf[UART1_TX_SIZE];

/* BDMA 只能访问 SRAM4 / RAM_D3 (0x38000000) */
__attribute__((section(".dma_buffers_d3"), aligned(32)))
uint8_t spi6_tx_buf[SPI6_TX_SIZE];