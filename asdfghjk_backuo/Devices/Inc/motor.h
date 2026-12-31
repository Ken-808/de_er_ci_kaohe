//
// motor.h —— 电机对象（以 DJI M3508/GM6020 反馈帧为例）
//

#ifndef MOTOR_H
#define MOTOR_H

#include <stdint.h>
#include <stdbool.h>
#include "main.h"              /* FDCAN_HandleTypeDef */

/* 电机型号（协议）—— 以后支持新电机就在这里加 */
typedef enum
{
    MOTOR_MODEL_GM6020 = 0,    /* DJI GM6020 电流模式：反馈 0x204+ID，控制帧 0x1FE（ID1~4）/ 0x2FE（ID5~7） */
} motor_model_t;

typedef struct
{
    FDCAN_HandleTypeDef *hfdcan;   /* 这台电机挂在哪条 CAN 总线上 */
    uint32_t ctrl_id;      /* 控制帧 ID（0x200/0x1FF/0x1FE/0x2FE...） */
    uint32_t fb_id;        /* 反馈帧 ID（0x201~0x208 / 0x205~0x20B） */
    uint8_t  id;           /* 电机 ID（1~7） */
    motor_model_t model;   /* 型号 / 协议 */
    uint8_t  slot;         /* 在 4 台一帧的控制帧里的槽位（0~3） */

    /* 反馈原始值 */
    uint16_t angle;        /* 机械角度 0~8191 */
    int16_t  speed;        /* 转速 (rpm) */
    int16_t  current;      /* 实际电流（原始值） */
    uint8_t  temp;         /* 温度 (℃) */

    bool     online;       /* 是否收到过反馈 */
    uint32_t last_rx_ms;   /* 上次收到反馈的时刻 */
} motor_t;

/* 弱函数：型号 + ID → 控制帧 / 反馈帧 / 槽位。
   默认实现（GM6020）在 motor.c；想换协议就在自己文件里写一个同名函数（不加 __weak）覆盖它 */
void motor_resolve(motor_model_t model, uint8_t id,
                   uint32_t *ctrl_id, uint32_t *fb_id, uint8_t *slot);

/* 弱函数：反馈帧解析（把帧数据填进 m->angle/speed/current/temp）。
   默认实现（DJI 格式）在 motor.c；换型号写同名函数（不加 __weak）覆盖它。
   返回 true = 解析成功（时间戳和 online 由 motor_on_feedback 统一填） */
bool motor_parse_feedback(motor_model_t model, const uint8_t *data, uint8_t len, motor_t *m);

/**
 * @brief 初始化一个电机对象并注册 CAN 接收路由
 * @param id     电机 ID（GM6020：1~7）
 * @param model  型号 / 协议（见 motor_model_t）
 * @retval true = 注册成功
 */
bool motor_init(motor_t *m, FDCAN_HandleTypeDef *hfdcan, uint8_t id, motor_model_t model);

/**
 * @brief 在任务里周期调用：超过 MOTOR_OFFLINE_MS 没反馈就判离线
 */
void motor_check_timeout(motor_t *m);

/**
 * @brief 发单台电机的电流指令（自动按 m->ctrl_id / m->slot 组成 4 槽帧，其他槽 0）
 */
void motor_send_current(motor_t *m, int16_t cmd);

/**
 * @brief 发一帧 DJI 电流指令，4 个 int16 大端
 * @param hfdcan 哪条 CAN 总线
 * @param ctrl_id 控制帧 ID
 */
void dji_send_current(FDCAN_HandleTypeDef *hfdcan, uint32_t ctrl_id,
                      int16_t c1, int16_t c2, int16_t c3, int16_t c4);

#endif /* MOTOR_H */
