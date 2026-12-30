//
// motor.c —— 电机对象
// 反馈帧解析用的是 DJI 电机（M3508/GM6020）的格式：
//   [0..1] 角度  [2..3] 转速  [4..5] 电流  [6] 温度  [7] 保留
// 达妙电机的反馈格式不同，换电机时要改 motor_on_feedback()。
//
// 参考来源：
//   · 反馈帧/控制帧格式：DJI RoboMaster GM6020、M3508、M2006 用户手册
//     （反馈 0x201~0x208 / 0x205~0x20B，控制 0x200 / 0x1FF / 0x1FE / 0x2FE）
//

#include "motor.h"
#include "bsp_can.h"
#include "fdcan.h"
#include "bsp_config.h"    /* MOTOR_OFFLINE_MS */

/* 收到该电机的反馈帧时被调用（★ 中断上下文，只搬数据） */
static void motor_on_feedback(void *ctx, uint32_t id,
                              const uint8_t *data, uint8_t len)
{
    motor_t *m = (motor_t *)ctx;
    if (len < 8) return;

    m->angle      = (uint16_t)((data[0] << 8) | data[1]);
    m->speed      = (int16_t)((data[2] << 8) | data[3]);
    m->current    = (int16_t)((data[4] << 8) | data[5]);//记得问什么来着
    m->temp       = data[6];
    m->last_rx_ms = HAL_GetTick();
    m->online     = true;

    (void)id;
}

bool motor_init(motor_t *m, FDCAN_HandleTypeDef *hfdcan, uint32_t ctrl_id, uint32_t fb_id)// 电机,总线,控制id,反馈id
{
    m->hfdcan  = hfdcan;
    m->ctrl_id = ctrl_id;
    m->fb_id   = fb_id;
    m->online  = false;//还未上线

    return bsp_can_add_route(hfdcan, fb_id, motor_on_feedback, m);//注册
}

void motor_check_timeout(motor_t *m)
{
    if (m->online && (HAL_GetTick() - m->last_rx_ms) > MOTOR_OFFLINE_MS)
    {
        m->online = false;
    }
}

/* 发一帧 DJI 电流指令：4 个 int16，大端 */
void dji_send_current(FDCAN_HandleTypeDef *hfdcan, uint32_t ctrl_id,
                      int16_t c1, int16_t c2, int16_t c3, int16_t c4)
{
    uint8_t d[8];

    d[0] = (uint8_t)(c1 >> 8);  d[1] = (uint8_t)(c1 & 0xFF);
    d[2] = (uint8_t)(c2 >> 8);  d[3] = (uint8_t)(c2 & 0xFF);
    d[4] = (uint8_t)(c3 >> 8);  d[5] = (uint8_t)(c3 & 0xFF);
    d[6] = (uint8_t)(c4 >> 8);  d[7] = (uint8_t)(c4 & 0xFF);

    a(ctrl_id, d, 8, hfdcan);
}
