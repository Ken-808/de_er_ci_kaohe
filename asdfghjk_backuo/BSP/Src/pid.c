//
// Created by chens on 2026/12/21.
//
// 参考来源：
//   · PID 结构（leiji/leijidemax/outputmax/error…）：本人 F103 工程 Core/Src/pid.c
//

#include "pid.h"

int16_t Calc_SpeedPID(pid_t *pid, float target, float feedback, float dt)
{
    pid->error = target - feedback;

    if (dt <= 0.0f) dt = 0.001f;   /* 防止除 0 */

    pid->leiji += pid->error * dt;
    if (pid->leiji >  pid->leijidemax) pid->leiji =  pid->leijidemax;
    if (pid->leiji < -pid->leijidemax) pid->leiji = -pid->leijidemax;

    float derivative = (pid->error - pid->last_error) / dt;
    pid->last_error = pid->error;

    float output = pid->error * pid->Kp + pid->leiji * pid->Ki
                 - derivative * pid->Kd;

    if (output >  pid->outputmax) output =  pid->outputmax;
    if (output < -pid->outputmax) output = -pid->outputmax;

    return (int16_t)output;
}

/* 角度环（考古第一轮考核的角度 PID）：
   误差 = 目标角 - 实际俯仰角；微分直接用陀螺仪角速度（照 F103 的写法）*/
int16_t Calc_AnglePID(pid_t *pid, float target, float pitch, float gyro_rate, float dt)
{
    pid->error = target - pitch;

    if (dt <= 0.0f) dt = 0.001f;   /* 防止除 0 */

    pid->leiji += pid->error * dt;
    if (pid->leiji >  pid->leijidemax) pid->leiji =  pid->leijidemax;
    if (pid->leiji < -pid->leijidemax) pid->leiji = -pid->leijidemax;

    float derivative = gyro_rate;

    float output = pid->error * pid->Kp + pid->leiji * pid->Ki
                 - derivative * pid->Kd;

    if (output >  pid->outputmax) output =  pid->outputmax;
    if (output < -pid->outputmax) output = -pid->outputmax;

    return (int16_t)output;
}
