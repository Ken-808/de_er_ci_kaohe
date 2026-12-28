//
// ins.c —— INS 姿态解算（Mahony 互补滤波）
// 出处：第一轮考核的 ins（F103 工程 Core/Src/ins.c，原 MPU6050 版）稍微改了改：
//   原始数据来源换成 BMI088，另加了上电 2s 陀螺零偏校准 / 重力初始化姿态
//

#include "ins.h"

#include <math.h>
#include <string.h>

#include "main.h"
#include "bsp_imu.h"
#include "cmsis_os2.h"          /* osDelay（校准循环里让出 CPU） */

// 滤波参数
#define INS_KP           0.8f           // 加速度计比例增益（越大收敛越快、越受振动影响）
#define INS_GYRO_ACC_LPF 0.3f           // 角加速度低通系数（0~1）
#define RAD2DEG          57.2957795f    // 弧度转角度
#define DEG2RAD          0.0174532925f  // 角度转弧度

static ins_data_t _data;

static float _gyro_prev[3];     // 上一次的角速度，用于求角加速度
static uint32_t _last_tick;     // 上一次更新的时间戳
static uint8_t _inited;         // 是否已初始化
static uint8_t _first;          // 是否为第一次更新
static int16_t _yaw_round_count;// 偏航角累计圈数
static float _yaw_last;         // 上一次的偏航角，用于判断跳变
static float _gyro_bias[3];     // 陀螺零偏（ins_calibrate 里测出来，ins_update 里减）

void ins_init(void) {
    /* 传感器初始化（bmi088_init）由任务负责；这里只清内部状态 */
    memset(&_data, 0, sizeof(_data));
    _data.q[0] = 1.0f;            // 初始姿态为单位四元数

    memset(_gyro_prev, 0, sizeof(_gyro_prev));
    memset(_gyro_bias, 0, sizeof(_gyro_bias));
    _yaw_round_count = 0;
    _yaw_last = 0.0f;
    _first = 1;
    _last_tick = HAL_GetTick();
    _inited = 1;
}

/* ==================== 上电校准：静止 2s 测陀螺零偏 + 重力初始化姿态 ==================== */
void ins_calibrate(void) {
    const uint32_t CALI_MS = 2000;
    uint32_t t0 = HAL_GetTick();
    uint32_t cnt = 0;
    float sum_g[3] = {0, 0, 0};
    float sum_a[3] = {0, 0, 0};

    while ((HAL_GetTick() - t0) < CALI_MS) {
        _088_x_y_z_number_t g, a;
        bmi088_read_anglespeed(&g);
        bmi088_read_acceleration(&a);

        sum_g[0] += (float)g.x;  sum_g[1] += (float)g.y;  sum_g[2] += (float)g.z;
        sum_a[0] += (float)a.x;  sum_a[1] += (float)a.y;  sum_a[2] += (float)a.z;
        cnt++;
        osDelay(1);
    }
    if (cnt == 0) {
        return;
    }

    /* 陀螺平均 = 零偏（以后读数要减掉） */
    for (uint8_t i = 0; i < 3; i++) {
        _gyro_bias[i] = sum_g[i] / (float)cnt;
    }

    /* 加速度计平均 = 重力方向 → 初始化 roll / pitch（yaw 设为 0） */
    float ax = sum_a[0] / (float)cnt;
    float ay = sum_a[1] / (float)cnt;
    float az = sum_a[2] / (float)cnt;
    float r = 0.5f * atan2f(ay, az);
    float p = 0.5f * atan2f(-ax, sqrtf(ay * ay + az * az));
    float cr = cosf(r), sr = sinf(r), cp = cosf(p), sp = sinf(p);

    _data.q[0] = cr * cp;
    _data.q[1] = sr * cp;
    _data.q[2] = cr * sp;
    _data.q[3] = -sr * sp;

    _data.timestamp = HAL_GetTick();
    _last_tick = _data.timestamp;
}

void ins_update(void) {
    if (!_inited) {
        return;
    }

    /* ------------- 原始数据：BMI088（角速度 °/s，加速度 g） ------------- */
    _088_x_y_z_number_t agl, acc;
    bmi088_read_anglespeed(&agl);
    bmi088_read_acceleration(&acc);

    ins_raw_t raw;
    raw.gyro[0]  = (float)agl.x;
    raw.gyro[1]  = (float)agl.y;
    raw.gyro[2]  = (float)agl.z;
    raw.accel[0] = (float)acc.x;
    raw.accel[1] = (float)acc.y;
    raw.accel[2] = (float)acc.z;

    /* 减掉陀螺零偏（ins_calibrate 测的） */
    raw.gyro[0] -= _gyro_bias[0];
    raw.gyro[1] -= _gyro_bias[1];
    raw.gyro[2] -= _gyro_bias[2];

    _data.raw = raw;
    _data.timestamp = HAL_GetTick();

    // 计算积分周期 dt
    float dt = (float)(_data.timestamp - _last_tick) / 1000.0f;
    _last_tick = _data.timestamp;
    if (dt <= 0.0f || dt > 0.5f) {
        dt = 0.001f;
    }

    // 角速度直接输出（°/s）
    for (uint8_t i = 0; i < 3; i++) {
        _data.gyro[i] = raw.gyro[i];
    }

    // 角加速度 = 角速度差分，一阶低通抑制噪声（°/s²）
    if (_first) {
        for (uint8_t i = 0; i < 3; i++) {
            _gyro_prev[i] = raw.gyro[i];
            _data.gyro_accel[i] = 0.0f;
        }
    } else {
        for (uint8_t i = 0; i < 3; i++) {
            float da = (raw.gyro[i] - _gyro_prev[i]) / dt;
            _data.gyro_accel[i] += INS_GYRO_ACC_LPF * (da - _data.gyro_accel[i]);
            _gyro_prev[i] = raw.gyro[i];
        }
    }

    // 加速度计归一化，得到重力方向
    float ax = raw.accel[0], ay = raw.accel[1], az = raw.accel[2];
    float acc_norm = sqrtf(ax * ax + ay * ay + az * az);
    if (acc_norm > 0.0001f) {
        ax /= acc_norm;
        ay /= acc_norm;
        az /= acc_norm;
    }

    float q0 = _data.q[0], q1 = _data.q[1], q2 = _data.q[2], q3 = _data.q[3];

    // 由四元数估计重力方向（半矢量）
    float halfvx = q1 * q3 - q0 * q2;
    float halfvy = q0 * q1 + q2 * q3;
    float halfvz = q0 * q0 - 0.5f + q3 * q3;

    // 测量重力与估计重力的叉积，作为姿态误差
    float halfex = ay * halfvz - az * halfvy;
    float halfey = az * halfvx - ax * halfvz;
    float halfez = ax * halfvy - ay * halfvx;

    // 比例反馈修正角速度（四元数积分需要 rad/s）
    float gx = raw.gyro[0] * DEG2RAD + 2.0f * INS_KP * halfex;
    float gy = raw.gyro[1] * DEG2RAD + 2.0f * INS_KP * halfey;
    float gz = raw.gyro[2] * DEG2RAD + 2.0f * INS_KP * halfez;

    // 一阶龙格库塔法积分四元数
    float half_t = 0.5f * dt;
    float qa = q0, qb = q1, qc = q2;
    q0 += (-qb * gx - qc * gy - q3 * gz) * half_t;
    q1 += ( qa * gx + qc * gz - q3 * gy) * half_t;
    q2 += ( qa * gy - qb * gz + q3 * gx) * half_t;
    q3 += ( qa * gz + qb * gy - qc * gx) * half_t;

    // 四元数归一化
    float q_norm = sqrtf(q0 * q0 + q1 * q1 + q2 * q2 + q3 * q3);
    if (q_norm > 0.0001f) {
        q0 /= q_norm;
        q1 /= q_norm;
        q2 /= q_norm;
        q3 /= q_norm;
    }
    _data.q[0] = q0;
    _data.q[1] = q1;
    _data.q[2] = q2;
    _data.q[3] = q3;

    // 四元数转欧拉角（输出为 °）
    _data.roll = atan2f(2.0f * (q0 * q1 + q2 * q3),
                        1.0f - 2.0f * (q1 * q1 + q2 * q2)) * RAD2DEG;
    float sp = 2.0f * (q0 * q2 - q3 * q1);
    if (sp > 1.0f) {
        sp = 1.0f;
    } else if (sp < -1.0f) {
        sp = -1.0f;
    }
    _data.pitch = asinf(sp) * RAD2DEG;
    _data.yaw = atan2f(2.0f * (q0 * q3 + q1 * q2),
                       1.0f - 2.0f * (q2 * q2 + q3 * q3)) * RAD2DEG;

    // 累计偏航角，处理 ±180° 跳变
    if (_first) {
        _yaw_last = _data.yaw;
        _first = 0;
    }
    float d_yaw = _data.yaw - _yaw_last;
    if (d_yaw < -180.0f) {
        _yaw_round_count++;
    } else if (d_yaw > 180.0f) {
        _yaw_round_count--;
    }
    _yaw_last = _data.yaw;
    _data.yaw_total_angle = _data.yaw + (float)_yaw_round_count * 360.0f;
}

ins_data_t *ins_data(void) {
    return &_data;
}

const float *ins_get_gyro(void) {
    return _data.gyro;
}

const float *ins_get_gyro_accel(void) {
    return _data.gyro_accel;
}
