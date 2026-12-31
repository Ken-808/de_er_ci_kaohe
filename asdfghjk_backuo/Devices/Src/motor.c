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

/* ==================== 型号/ID → 帧号 的弱函数 ==================== */
/* 默认实现：GM6020 电流模式
     反馈帧 = 0x204 + ID（ID1 → 0x205 … ID7 → 0x20B）
     控制帧：ID1~4 → 0x1FE（槽 0~3）；ID5~7 → 0x2FE（槽 0~2）
   想换协议（M3508、达妙…）：在自己文件里写一个同名函数，不加 __weak 就会覆盖这个默认实现 */
__weak void motor_resolve(motor_model_t model, uint8_t id,
                          uint32_t *ctrl_id, uint32_t *fb_id, uint8_t *slot)
{
    (void)model;                       /* 目前只有 GM6020 一种协议 */

    *fb_id = 0x204U + id;
    if (id <= 4U)
    {
        *ctrl_id = 0x1FEU;            /* GM6020 电流模式，ID1~4 */
        *slot    = (uint8_t)(id - 1U);
    }
    else
    {
        *ctrl_id = 0x2FEU;            /* GM6020 电流模式，ID5~7 */
        *slot    = (uint8_t)(id - 5U);
    }
}

/* 弱函数：反馈帧解析（默认实现 = DJI 格式）
   想换型号就在自己文件里写一个同名函数（不加 __weak）覆盖它：
   把 data 填进 m->angle / speed / current / temp，解析成功返回 true */
__weak bool motor_parse_feedback(motor_model_t model, const uint8_t *data, uint8_t len, motor_t *m)
{
    (void)model;

    if (len < 8) return false;

    m->angle      = (uint16_t)((data[0] << 8) | data[1]);
    m->speed      = (int16_t)((data[2] << 8) | data[3]);
    m->current    = (int16_t)((data[4] << 8) | data[5]);
    m->temp       = data[6];
    return true;
}

/* 收到该电机的反馈帧时被调用（★ 中断上下文，只搬数据） */
static void motor_on_feedback(void *ctx, uint32_t id,
                              const uint8_t *data, uint8_t len)
{
    motor_t *m = (motor_t *)ctx;

    if (motor_parse_feedback(m->model, data, len, m))
    {
        m->last_rx_ms = HAL_GetTick();
        m->online     = true;
    }

    (void)id;
}

bool motor_init(motor_t *m, FDCAN_HandleTypeDef *hfdcan, uint8_t id, motor_model_t model)
{
    uint32_t ctrl_id = 0, fb_id = 0;
    uint8_t slot = 0;

    motor_resolve(model, id, &ctrl_id, &fb_id, &slot);   /* 型号+ID → 帧号（弱函数） */

    m->hfdcan  = hfdcan;
    m->ctrl_id = ctrl_id;
    m->fb_id   = fb_id;
    m->id      = id;
    m->model   = model;
    m->slot    = slot;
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

/* 发单台电机的电流指令：自动用 m->ctrl_id / m->slot 组 4 槽帧（其他槽 0） */
void motor_send_current(motor_t *m, int16_t cmd)
{
    int16_t c[4] = {0, 0, 0, 0};

    if (m == NULL || m->hfdcan == NULL || m->slot > 3U) return;
    c[m->slot] = cmd;
    dji_send_current(m->hfdcan, m->ctrl_id, c[0], c[1], c[2], c[3]);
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
