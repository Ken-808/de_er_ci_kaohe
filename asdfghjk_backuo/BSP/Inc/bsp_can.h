//
// Created by chens on 2026/12/15.
//

#ifndef BSP_CAN_H
#define BSP_CAN_H
#include "main.h"




extern FDCAN_TxHeaderTypeDef txHeader;
HAL_StatusTypeDef a(uint32_t id,const uint8_t*data, uint32_t length,FDCAN_HandleTypeDef* hfdcan);
HAL_StatusTypeDef b(FDCAN_HandleTypeDef* hfdcan,uint32_t id);
#endif //BSP_CAN_H
