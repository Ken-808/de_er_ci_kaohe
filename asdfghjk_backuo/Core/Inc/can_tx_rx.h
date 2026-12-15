//
// Created by chens on 2026/12/15.
//

#ifndef ASDFGHJK_CAN_TX_RX_H
#define ASDFGHJK_CAN_TX_RX_H
#include "main.h"




extern FDCAN_TxHeaderTypeDef txHeader;
HAL_StatusTypeDef a(uint32_t id,const uint8_t*data, uint32_t length,FDCAN_HandleTypeDef* hfdcan);
#endif //ASDFGHJK_CAN_TX_RX_H
