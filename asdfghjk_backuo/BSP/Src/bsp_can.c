//
// Created by chens on 2026/12/15.
//
// 参考来源：
//   · 接收路由表 + 回调 的设计参考 trobot (https://github.com/lym12321/trobot) bsp/src/can.c
//   · FDCAN 过滤/发送/接收 API：STM32H7 HAL 文档 (stm32h7xx_hal_fdcan.h)
//
#include "bsp_can.h"

#include "fdcan.h"
#include "bsp_config.h"

FDCAN_TxHeaderTypeDef txHeader = {0};

/* ==================== 接收路由表（私有） ==================== */
#define BSP_CAN_ROUTE_MAX  16//最大的路由表容量

typedef struct
{
    FDCAN_HandleTypeDef *hfdcan;//哪一路 CAN
    uint32_t        id;
    bsp_can_rx_cb_t cb;//函数地址:callback
    void           *ctx;
} bsp_can_route_t;

static bsp_can_route_t g_routes[BSP_CAN_ROUTE_MAX];//!!!!//
static uint8_t         g_route_cnt = 0;

bool bsp_can_add_route(FDCAN_HandleTypeDef *hfdcan, uint32_t id, bsp_can_rx_cb_t cb, void *ctx)//cb填等我电机写完的feedback
{
    if (g_route_cnt >= BSP_CAN_ROUTE_MAX) return false;
    if (hfdcan == NULL || cb == NULL || id > 0x7FF) return false;

    for (uint8_t i = 0; i < g_route_cnt; i++)              /* 同一 (hfdcan, id) 不能重复 */
        if (g_routes[i].hfdcan == hfdcan && g_routes[i].id == id) return false;

    g_routes[g_route_cnt].hfdcan = hfdcan;
    g_routes[g_route_cnt].id   = id;
    g_routes[g_route_cnt].cb   = cb;
    g_routes[g_route_cnt].ctx  = ctx;
    g_route_cnt++;
    return true;
}

/* 按 (hfdcan, id) 查表并调用回调 */
static void can_dispatch(FDCAN_HandleTypeDef *hfdcan, uint32_t id, const uint8_t *data, uint8_t len)
{
    for (uint8_t i = 0; i < g_route_cnt; i++)
    {
        if (g_routes[i].hfdcan == hfdcan && g_routes[i].id == id)
        {
            g_routes[i].cb(g_routes[i].ctx, id, data, len);
            return;
        }
    }
}

bool bsp_can_init(FDCAN_HandleTypeDef *hfdcan)
{
    FDCAN_FilterTypeDef f = {0};

    if (hfdcan == NULL) return false;

    f.IdType       = FDCAN_STANDARD_ID;
    f.FilterIndex  = 0;
    f.FilterType   = FDCAN_FILTER_MASK;
    f.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
    f.FilterID1    = CAN_FILTER_ID;
    f.FilterID2    = CAN_FILTER_MASK;

    if (HAL_FDCAN_ConfigFilter(hfdcan, &f) != HAL_OK) return false;
    if (HAL_FDCAN_Start(hfdcan) != HAL_OK) return false;
    if (HAL_FDCAN_ActivateNotification(hfdcan, FDCAN_IT_RX_FIFO0_NEW_MESSAGE, 0) != HAL_OK) return false;

    return true;
}
HAL_StatusTypeDef a(uint32_t id,const uint8_t*data, uint32_t length,FDCAN_HandleTypeDef* hfdcan)
{
    txHeader.Identifier           = id;
    txHeader.IdType               = FDCAN_STANDARD_ID;
    txHeader.TxFrameType          = FDCAN_DATA_FRAME;
    txHeader.DataLength           = length;
    txHeader.ErrorStateIndicator  = FDCAN_ESI_ACTIVE;
    txHeader.BitRateSwitch        = FDCAN_BRS_OFF;
    txHeader.FDFormat             = FDCAN_CLASSIC_CAN;
    txHeader.TxEventFifoControl   = FDCAN_NO_TX_EVENTS;
    txHeader.MessageMarker        = 0;
    return HAL_FDCAN_AddMessageToTxFifoQ(hfdcan, &txHeader, data);
    
}

void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo0ITs)
{
    (void)RxFifo0ITs;//不要

    FDCAN_RxHeaderTypeDef rxHeader;
    uint8_t rxData[8];

    /* FIFO 里可能积压多帧，一次全部取完 */
    while (HAL_FDCAN_GetRxFifoFillLevel(hfdcan, FDCAN_RX_FIFO0) > 0)
    {
        if (HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &rxHeader, rxData) != HAL_OK) break;//暴力炸,炸完为止

        can_dispatch(hfdcan, rxHeader.Identifier, rxData, (uint8_t)rxHeader.DataLength);
    }
}


