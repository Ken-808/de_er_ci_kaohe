//
// Created by chens on 2026/12/15.
//

#ifndef BSP_CAN_H
#define BSP_CAN_H
#include "main.h"
#include <stdbool.h>




extern FDCAN_TxHeaderTypeDef txHeader;
HAL_StatusTypeDef a(uint32_t id,const uint8_t*data, uint32_t length,FDCAN_HandleTypeDef* hfdcan);


/* 配置过滤器 + 启动 CAN + 打开接收中断（原来写在 main.c 的 USER CODE 2 里） */
bool bsp_can_init(FDCAN_HandleTypeDef *hfdcan);

/* ==================== CAN 接收路由表 ==================== */

/* 接收回调：ctx 是注册时给的指针（一般是电机对象指针） */
typedef void (*bsp_can_rx_cb_t)(void *ctx, uint32_t id,
                                const uint8_t *data, uint8_t len);

/* 注册一条路由：从 hfdcan 收到 id 就调 cb(ctx, id, data, len) */
bool bsp_can_add_route(FDCAN_HandleTypeDef *hfdcan, uint32_t id,
                       bsp_can_rx_cb_t cb, void *ctx);

#endif //BSP_CAN_H
