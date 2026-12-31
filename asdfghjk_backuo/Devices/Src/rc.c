//
// rc.c —— DR16 遥控器（DBUS 协议）
// 帧：18 字节，14ms 一帧，100000 8E1（板上已有反相电路）
//
// 参考来源：
//   · DJI 《DT7&DR16 遥控器（接收机）用户手册》——DBUS 帧结构 + 官方附录示例代码
//     （ch0~ch3 位偏移 0/11/22/33，s1/s2 在 d[5] 高位）
//

#include "rc.h"
#include "usart.h"              /* huart5 */
#include "main.h"               /* HAL_GetTick / HAL_UARTEx_ReceiveToIdle_IT */

rc_t rc;

static uint8_t rc_buf[18];      /* DBUS 一帧 */

/* UART5 接收事件回调（空闲或收满都会进来），Size = 这次实际收到多少字节。
   用“空闲接收”来对齐帧边界：DBUS 一帧 18 字节、帧间有 ~12ms 空闲；
   只有恰好 18 字节才认为是完整帧，其它（起手没对齐/错位）直接丢掉重收。 */
static void rc_rx_event(UART_HandleTypeDef *huart, uint16_t Size)
{
    (void)huart;

    if (Size == sizeof(rc_buf))
    {
        rc_on_rx();
    }
    /* 不管收了多少，都重新开接收（上一帧已经在空闲处结束了） */
    HAL_UARTEx_ReceiveToIdle_IT(&huart5, rc_buf, sizeof(rc_buf));
}

void rc_init(void)
{
    HAL_UART_RegisterRxEventCallback(&huart5, rc_rx_event);
    HAL_UARTEx_ReceiveToIdle_IT(&huart5, rc_buf, sizeof(rc_buf));
}

/* 解析一帧（18 字节）→ 通道/拨杆 + 时间戳 + online */
void rc_on_rx(void)
{
    const uint8_t *d = rc_buf;

    rc.ch[0] = (uint16_t)((d[0] | (d[1] << 8)) & 0x07FF);
    rc.ch[1] = (uint16_t)(((d[1] >> 3) | (d[2] << 5)) & 0x07FF);
    rc.ch[2] = (uint16_t)(((d[2] >> 6) | (d[3] << 2) | (d[4] << 10)) & 0x07FF);
    rc.ch[3] = (uint16_t)(((d[4] >> 1) | (d[5] << 7)) & 0x07FF);

    rc.s1 = (uint8_t)((d[5] >> 6) & 0x03);
    rc.s2 = (uint8_t)((d[5] >> 4) & 0x03);

    rc.last_rx_ms = HAL_GetTick();
    rc.online     = true;
}

/* 超过 RC_OFFLINE_MS 没收到帧 → online = false（断联） */
void rc_check_timeout(rc_t *r)
{
    if (r->online && (HAL_GetTick() - r->last_rx_ms) > RC_OFFLINE_MS)
        r->online = false;
}

/* 摇杆原始值 364~1684 → -1.0 ~ +1.0（中位死区 RC_STICK_DEADZONE → 0） */
float rc_stick(uint16_t raw)
{
    float v = ((float)raw - 1024.0f) / 660.0f;
    if (v >  1.0f) v =  1.0f;
    if (v < -1.0f) v = -1.0f;
    if (v > -RC_STICK_DEADZONE && v < RC_STICK_DEADZONE) v = 0.0f;   /* 中位死区 */
    return v;
}
