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
#include "main.h"               /* HAL_GetTick / HAL_UART_Receive_IT */

rc_t rc;

static uint8_t rc_buf[18];      /* DBUS 一帧 */

/* UART5 自己的接收完成回调（按串口注册，不再抢全局 HAL_UART_RxCpltCallback） */
static void rc_rx_cplt(UART_HandleTypeDef *huart)
{
    (void)huart;
    rc_on_rx();
}

void rc_init(void)
{
    HAL_UART_RegisterCallback(&huart5, HAL_UART_RX_COMPLETE_CB_ID, rc_rx_cplt);
    HAL_UART_Receive_IT(&huart5, rc_buf, sizeof(rc_buf));
}

/* 收满 18 字节 → 解析 + 时间戳 + 续收 */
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

    HAL_UART_Receive_IT(&huart5, rc_buf, sizeof(rc_buf));   /* 续收下一帧 */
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
