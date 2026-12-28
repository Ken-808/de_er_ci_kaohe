//
// motor.h —— 电机对象（以 DJI M3508/GM6020 反馈帧为例）
//

#ifndef MOTOR_H
#define MOTOR_H

#include <stdint.h>
#include <stdbool.h>
#include "main.h"              /* FDCAN_HandleTypeDef */

typedef struct
{
    FDCAN_HandleTypeDef *hfdcan;   /* 这台电机挂在哪条 CAN 总线上 */
    uint32_t ctrl_id;      /* 控制帧 ID（0x200/0x1FF/0x1FE/0x2FE...） */
    uint32_t fb_id;        /* 反馈帧 ID（0x201~0x208 / 0x205~0x20B） */

    /* 反馈原始值 */
    uint16_t angle;        /* 机械角度 0~8191 */
    int16_t  speed;        /* 转速 (rpm) */
    int16_t  current;      /* 实际电流（原始值） */
    uint8_t  temp;         /* 温度 (℃) */

    bool     online;       /* 是否收到过反馈 */
    uint32_t last_rx_ms;   /* 上次收到反馈的时刻 */
} motor_t;

/**
 * @brief 初始化一个电机对象并注册 CAN 接收路由
 * @retval true = 注册成功
 */
bool motor_init(motor_t *m, FDCAN_HandleTypeDef *hfdcan, uint32_t ctrl_id, uint32_t fb_id);

/**
 * @brief 在任务里周期调用：超过 100ms 没反馈就判离线
 */
void motor_check_timeout(motor_t *m);

/**
 * @brief 发一帧 DJI 电流指令（0x200 或 0x1FF），4 个 int16 大端
 * @param hfdcan 哪条 CAN 总线
 * @param ctrl_id 0x200（1~4号）/ 0x1FF（5~8号）
 */
void dji_send_current(FDCAN_HandleTypeDef *hfdcan, uint32_t ctrl_id,
                      int16_t c1, int16_t c2, int16_t c3, int16_t c4);

#endif /* MOTOR_H */
