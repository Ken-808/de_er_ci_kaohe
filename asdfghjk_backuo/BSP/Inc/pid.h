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
} pid_t;

int16_t Calc_SpeedPID(pid_t *pid, float target, float feedback, float dt);

#endif //ASDFGHJK_PID_H
