//
// ins.h —— INS 姿态解算（Mahony 互补滤波）
// 出处：第一轮考核的 ins 稍微改了改
//

#ifndef INS_H
#define INS_H

#include <stdint.h>

/** 原始测量值：角速度 °/s，加速度 g */
typedef struct
{
    float gyro[3];
    float accel[3];
} ins_raw_t;

/** 姿态解算输出 */
typedef struct
{
    float q[4];                /**< 姿态四元数 [w, x, y, z] */
    float roll, pitch, yaw;    /**< 姿态角，单位 ° */
    float yaw_total_angle;     /**< 累计偏航角，单位 °，可超过 ±180 */
    float gyro[3];             /**< 角速度，单位 °/s */
    float gyro_accel[3];       /**< 角加速度，单位 °/s² */
    uint32_t timestamp;        /**< 更新时间戳，单位 ms */
    ins_raw_t raw;             /**< 本次读取的底层数据 */
} ins_data_t;

void ins_init(void);                      /**< 初始化姿态解算（当前留空） */
void ins_calibrate(void);                 /**< 上电静止 2s：陀螺零偏校准 + 用重力初始化姿态 */
void ins_update(void);                    /**< 执行一次姿态解算，需要周期性调用（>=1000Hz） */
ins_data_t *ins_data(void);
const float *ins_get_gyro(void);
const float *ins_get_gyro_accel(void);

#endif // INS_H
