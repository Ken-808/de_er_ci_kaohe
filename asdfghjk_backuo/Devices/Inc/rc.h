//
// rc.h —— DR16 遥控器（DBUS 协议，UART5）
// 18 字节 / 14ms 一帧 / 100000 8E1
//

#ifndef RC_H
#define RC_H

#include <stdint.h>
#include <stdbool.h>
#include "bsp_config.h"   /* RC_STICK_DEADZONE / RC_STICK_MAX_RPM / RC_OFFLINE_MS */

typedef struct
{
    uint16_t ch[4];       /* 摇杆原始值 364~1684，中位 1024 */
    uint8_t  s1, s2;      /* 拨杆：1=上 2=下 3=中 */
    bool     online;      /* 是否收到过帧 */
    uint32_t last_rx_ms;  /* 最近一帧的时间戳 */
} rc_t;

extern rc_t rc;

void  rc_init(void);              /* 启动 UART5 接收（main 里调一次） */
void  rc_on_rx(void);             /* UART5 收满 18 字节时由回调调 */
void  rc_check_timeout(rc_t *r);  /* 超过 RC_OFFLINE_MS 没帧 → online=false */

float rc_stick(uint16_t raw);     /* 364~1684 → -1.0 ~ +1.0（含死区） */

#endif /* RC_H */
