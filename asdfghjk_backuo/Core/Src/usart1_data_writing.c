//
// Created by chens on 2026/11/28.
//

#include "usart1_data_writing.h"
#include "queue.h"
#include <string.h>                 /* memcpy */

/* 单帧最大字节数：等于 usart_tx_t.data[] 的大小 */
#define UART1_TX_MAX   32

/**
 * @brief  从发送队列取一帧，拷进缓冲区，用 DMA 发出去
 *
 * @param  usart_tx_t_queue  发送队列（元素类型必须是 usart_tx_t）
 * @param  buf               DMA 发送缓冲区，必须 >= UART1_TX_MAX(32) 字节，
 *                           而且必须放在 RAM_D1（.dma_buffers 段），例如 uart1_tx_buf
 *
 * @retval pdPASS  成功启动了一次 DMA 发送
 * @retval pdFAIL  参数错 / 队列空 / 上一次 DMA 还没发完
 */
BaseType_t writingdma(QueueHandle_t usart_tx_t_queue, uint8_t *buf)
{
    usart_tx_t msg;                                             /* 从队列取出来的临时帧 */

    if (usart_tx_t_queue == NULL || (buf == NULL)) return pdFAIL;                /* 防御：队列句柄||缓冲区为空 */
    if (huart1.gState != HAL_UART_STATE_READY) return pdFAIL;//ai这句
    if (xQueueReceive(usart_tx_t_queue, &msg, 0) != pdPASS) return pdFAIL;
    /* 限幅*/
    uint16_t n = msg.len;
    if (n > UART1_TX_MAX) n = UART1_TX_MAX;//不加防溢ai老叫,但是我是真的想不到什么数据能超过32
    if (n == 0) return pdFAIL;

    memcpy(buf, msg.data, n);

    /* 启动 DMA 发送：发完由 UART_DMATransmitCplt 回调把 gState 恢复成 READY */
    if (HAL_UART_Transmit_DMA(&huart1, buf, n) != HAL_OK) return pdFAIL;

    return pdPASS;
}
