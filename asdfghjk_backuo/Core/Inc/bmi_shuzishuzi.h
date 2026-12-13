//
// Created by chens on 2026/12/13.
//

#ifndef REAL_ONE_FOR_TEST2_MPI_SHUZISHUZI_H
#define REAL_ONE_FOR_TEST2_MPI_SHUZISHUZI_H

#include <stdint.h>

typedef enum
{
    _088_ok = 0,            // ok
    SPI_error,              // spi出错
    ID_error,               // id出错
    zhizhen_error,          // 指针出错
} _088_t;

typedef struct
{
    double x, y, z;
} _088_x_y_z_number_t;

_088_t bmi088_init(void);                                                       // 初始化（内部先读ID自检）
_088_t bmi088_read_anglespeed(_088_x_y_z_number_t *_088number);                 // 读角速度，单位 °/s
_088_t bmi088_read_acceleration(_088_x_y_z_number_t *_088number);               // 读加速度，单位 g
_088_t bmi088_read_ID(uint8_t *acc_id, uint8_t *gyro_id);                       // 读芯片ID：acc=0x1E gyro=0x0F

#endif //REAL_ONE_FOR_TEST2_MPI_SHUZISHUZI_H
