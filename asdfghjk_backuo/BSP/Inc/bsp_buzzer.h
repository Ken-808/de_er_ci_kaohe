//
// bsp_buzzer.h —— 蜂鸣器（TIM12 CH2 / PB15，PWM 频率 ≈ 4kHz）
//

#ifndef BSP_BUZZER_H
#define BSP_BUZZER_H

#include <stdint.h>

#define BSP_BUZZER_MAX_DUTY  999U   /* 对应 TIM12 的 ARR */

void bsp_buzzer_set_duty(uint16_t duty);            /* 0 = 不响，999 = 最大（占空比 100%） */
void bsp_buzzer_beep(uint16_t duty, uint32_t ms);   /* 按 duty 响 ms 毫秒后自动关 */

#endif // BSP_BUZZER_H
