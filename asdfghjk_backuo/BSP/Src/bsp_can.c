//
// Created by chens on 2026/12/15.
//
#include "bsp_can.h"

#include "fdcan.h"

FDCAN_TxHeaderTypeDef txHeader = {0};
HAL_StatusTypeDef a(uint32_t id,const uint8_t*data, uint32_t length,FDCAN_HandleTypeDef* hfdcan)
{
    txHeader.Identifier           = id;                 /* 随便挑个标准 ID */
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
    FDCAN_RxHeaderTypeDef rxHeader;
    uint8_t rxData[8];

    if (hfdcan->Instance == FDCAN1)
    {
        if (HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &rxHeader, rxData) == HAL_OK)//我只开了fifo0,所以直接宏
        {
            /* rxHeader.Identifier → 帧 ID
               rxHeader.DataLength → DLC
               rxData[0..7]        → 数据 */
        }
    }
}


HAL_StatusTypeDef b(FDCAN_HandleTypeDef* hfdcan,uint32_t id)
{





}