//
// bsp_buzzer.c —— 蜂鸣器（TIM12 CH2 / PB15，PWM 频率 ≈ 4kHz）
// TIM12: PSC=68, ARR=999 → 275MHz / 69 / 1000 ≈ 4kHz（main 里已 HAL_TIM_PWM_Start）
//

#include "bsp_buzzer.h"
#include "tim.h"            /* htim12 */
#include "cmsis_os2.h"      /* osDelay */

void bsp_buzzer_set_duty(uint16_t duty)
{
    if (duty > BSP_BUZZER_MAX_DUTY) duty = BSP_BUZZER_MAX_DUTY;
    __HAL_TIM_SET_COMPARE(&htim12, TIM_CHANNEL_2, duty);
}

void bsp_buzzer_beep(uint16_t duty, uint32_t ms)
{
    bsp_buzzer_set_duty(duty);
    osDelay(ms);
    bsp_buzzer_set_duty(0);
}
