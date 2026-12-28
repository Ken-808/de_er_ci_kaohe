//
// Created by chens on 2026/11/28.
//
// 参考来源：
//   · USART1 接收（逐字节中断 + '!' 分帧）：照搬本人 F103 工程 Core/Src/HuanChongQu.c
//   · 发送队列 + DMA 发送：本项目自写
//

#include "bsp_uart.h"
#include "queue.h"
#include <string.h>                 /* memcpy */

/* 单帧最大字节数 = UART1_TX_SIZE（在 bsp_config.h 里） */
/**
 * @brief  从发送队列取一帧，拷进缓冲区，用 DMA 发出去
 *
 * @param  usart_tx_t_queue  发送队列（元素类型必须是 usart_tx_t）
 * @param  buf               DMA 发送缓冲区，必须 >= UART1_TX_SIZE 字节，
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
    if (n > UART1_TX_SIZE) n = UART1_TX_SIZE;//防溢：长度不能超过缓冲区
    if (n == 0) return pdFAIL;

    memcpy(buf, msg.data, n);

    /* 启动 DMA 发送：发完由 UART_DMATransmitCplt 回调把 gState 恢复成 READY */
    if (HAL_UART_Transmit_DMA(&huart1, buf, n) != HAL_OK) return pdFAIL;

    return pdPASS;
}

/* ==================== USART1 接收（照搬 F103 的 HuanChongQu.c） ==================== */
uint8_t receive[8] = {0};
volatile uint8_t which = 0;
volatile uint8_t done = 0;
int shuzi = 0;   //所有shuzi都可替换为SHUZI

/* USART1 自己的接收完成回调（按串口注册，不再是全局 HAL_UART_RxCpltCallback） */
static void bsp_uart_rx_cplt(UART_HandleTypeDef *huart)
{
    (void)huart;

    if (receive[which] != '!')
    {
        which++;
        if (which >= sizeof(receive)) which = 0;   /* 防越界（F103 原来没这行） */
    }
    else
    {
        receive[which] = '\0';
        which = 0;
        done = 1;
    }
    HAL_UART_Receive_IT(&huart1, &receive[which], 1);
}

/* 启动 USART1 接收（main 初始化时调一次） */
void bsp_uart_init(void)
{
    HAL_UART_RegisterCallback(&huart1, HAL_UART_RX_COMPLETE_CB_ID, bsp_uart_rx_cplt);
    HAL_UART_Receive_IT(&huart1, &receive[0], 1);
}
