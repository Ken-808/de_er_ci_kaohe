//
// Created by chens on 2026/12/21.
//

#ifndef ASDFGHJK_PID_H
#define ASDFGHJK_PID_H

#include <stdint.h>

typedef struct
{
    float Kp, Ki, Kd;
    float leiji, leijidemax;
    float outputmax;
    float error, last_error;
    float angle;                 /* 角度 PID 的目标角（F103 那套）*/
} pid_t;

int16_t Calc_SpeedPID(pid_t *pid, float target, float feedback, float dt);
int16_t Calc_AnglePID(pid_t *pid, float target, float pitch, float gyro_rate, float dt);

#endif //ASDFGHJK_PID_H
