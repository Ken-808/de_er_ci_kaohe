//
// Created by chens on 2026/12/13.
//
#include "bmi_shuzishuzi.h"
#include "spi.h"                    /* hspi2 */
#include "main.h"                   /* GPIO 宏 */

#include <string.h>

/* ==================== 环境选择（编译期） ==================== */
/* 1 = FreeRTOS 环境：延时用 osDelay，会主动让出 CPU
   0 = 裸机环境    ：延时用 HAL_Delay，自旋等待
   ⚠️ 选 1 时，bmi088_init() 只能在【任务里】调用，
      不能在 osKernelStart() 之前调（那时 osDelay 不可用）。                */
#define CHANGE_HUANJING_MODE    1

#if CHANGE_HUANJING_MODE
#include "cmsis_os2.h"              /* 只有 RTOS 环境才需要这个头文件 */
#endif

//引脚配置以后在mx改了
//换算单位
#define GYRO_LSB_PER_DPS    16.384f         /* ±2000 °/s 时 */
#define ACCEL_LSB_PER_G     5460.0f         /* ±6g 时 */

/* ==================== 寄存器地址 ==================== */
#define REG_CHIPID              0x00        /* 两个芯片的 ID 都在 0x00 */
#define REG_GYRO_SOFTRESET      0x14
#define REG_GYRO_RANGE          0x0F
#define REG_GYRO_BANDWIDTH      0x10
#define REG_GYRO_RATE_X         0x02        /* 角速度数据起点 */
#define REG_ACCEL_SOFTRESET     0x7E
#define REG_ACCEL_RANGE         0x41
#define REG_ACCEL_CONF          0x40
#define REG_ACCEL_X             0x12        /* 加速度数据起点 */

#define ID_ACCEL                0x1E        /* 加速度计的 ID 值 */
#define ID_GYRO                 0x0F        /* 陀螺仪的 ID 值 */
#define SOFTRESET_CMD           0xB6        /* 软复位命令字 */

#define IMU_SPI_TIMEOUT         10          /* SPI 超时 ms */

/* ==================== 延时：按宏选实现（编译期裁剪，零运行时开销） ==================== */
static void imu_delay(int delay)
{
    if (CHANGE_HUANJING_MODE)osDelay(delay);
    else HAL_Delay(delay);
}

/* ==================== 底层：读一个寄存器 ==================== */
static uint8_t readreg(GPIO_TypeDef *csport, uint16_t cspin, uint8_t reg)//GPIOC,GPIO_PIN_O/3,reg用宏
{
    uint8_t tx[2];
    uint8_t rx[2];

    tx[0] = reg | 0x80;                                     /* 读命令：地址最高位置 1 10000000*/
    tx[1] = 0x00;                                           /* 占位字节，产生第 2 个 8 位时钟 */

    HAL_GPIO_WritePin(csport, cspin, GPIO_PIN_RESET);       /* 拉低片选，选中芯片 */
    HAL_SPI_TransmitReceive(&hspi2, tx, rx, 2, IMU_SPI_TIMEOUT);
    HAL_GPIO_WritePin(csport, cspin, GPIO_PIN_SET);         /* 拉高片选，释放总线 */

    return rx[1];                                           /* rx[0] 是垃圾，rx[1] 才是数据 */
}

/* ==================== 底层：写一个寄存器 ==================== */
static void writereg(GPIO_TypeDef *csport, uint16_t cspin, uint8_t reg, uint8_t val)//GPIOC,GPIO_PIN_O/3,reg用宏
{
    uint8_t tx[2];

    tx[0] = reg & 0x7F;                                     /* 写命令：地址最高位清 0 */
    tx[1] = val;                                            /* 要写入的值 */

    HAL_GPIO_WritePin(csport, cspin, GPIO_PIN_RESET);       /* 选中 */
    HAL_SPI_Transmit(&hspi2, tx, 2, IMU_SPI_TIMEOUT);       /* 只发不收 */
    HAL_GPIO_WritePin(csport, cspin, GPIO_PIN_SET);         /* 释放 */
}

/* ==================== 底层：连读 6 字节 → 3 个 int16 ==================== */
static void readxyz(GPIO_TypeDef *csport, uint16_t cspin, uint8_t startreg,
                    int16_t *rawx, int16_t *rawy, int16_t *rawz)
{
    uint8_t tx[7] = {0};
    uint8_t rx[7] = {0};

    tx[0] = startreg | 0x80;                                /* 从起始寄存器开始连读 */

    HAL_GPIO_WritePin(csport, cspin, GPIO_PIN_RESET);       /* 选中 */
    HAL_SPI_TransmitReceive(&hspi2, tx, rx, 7, IMU_SPI_TIMEOUT);
    HAL_GPIO_WritePin(csport, cspin, GPIO_PIN_SET);         /* 释放 */

    *rawx = (int16_t)((rx[2] << 8) | rx[1]);                /* 小端：低字节在前 */
    *rawy = (int16_t)((rx[4] << 8) | rx[3]);
    *rawz = (int16_t)((rx[6] << 8) | rx[5]);
}

/* ==================== 读芯片 ID（自检） ==================== */
_088_t bmi088_read_ID(uint8_t *acc_id, uint8_t *gyro_id)
{
    if (acc_id == NULL || gyro_id == NULL)  return zhizhen_error;   /* 空指针防御 */

    *acc_id  = readreg(GPIOC, GPIO_PIN_0, REG_CHIPID);      /* CS0：加速度计 */
    *gyro_id = readreg(GPIOC, GPIO_PIN_3, REG_CHIPID);      /* CS1：陀螺仪 */

    if (*acc_id  != ID_ACCEL)  return ID_error;             /* 加速度计 ID 不对 */
    if (*gyro_id != ID_GYRO)   return ID_error;             /* 陀螺仪 ID 不对 */

    return _088_ok;
}

/* ==================== 初始化 ==================== */
_088_t bmi088_init(void)
{
    uint8_t acc_id, gyro_id;
    //自检
    _088_t ret = bmi088_read_ID(&acc_id, &gyro_id);
    if (ret != _088_ok) return ret;

    /* ---------- ② 加速度计软复位（CS0 = PC0） ---------- */
    writereg(GPIOC, GPIO_PIN_0, REG_ACCEL_SOFTRESET, SOFTRESET_CMD);
    imu_delay(80);                                            /* 加速度计复位要 80ms（比陀螺久） */
    uint8_t spishifofuweihao=readreg(GPIOC, GPIO_PIN_0, REG_CHIPID);
    if (spishifofuweihao!=ID_ACCEL)  return ID_error;

    /* ---------- ③ 陀螺仪软复位（CS1 = PC3） ---------- */
    writereg(GPIOC, GPIO_PIN_3, REG_GYRO_SOFTRESET, SOFTRESET_CMD);
    imu_delay(30);                                            /* 陀螺仪复位 30ms */

    /* ---------- ④ 加速度计：±6g，正常模式 400Hz ---------- */
    writereg(GPIOC, GPIO_PIN_0, REG_ACCEL_RANGE, 0x01);     /* ±6g */
    imu_delay(1);
    writereg(GPIOC, GPIO_PIN_0, REG_ACCEL_CONF, 0xA8);      /* 正常模式 400Hz */
    imu_delay(5);

    /* ---------- ⑤ 陀螺仪：±2000 °/s，ODR 400Hz ---------- */
    writereg(GPIOC, GPIO_PIN_3, REG_GYRO_RANGE, 0x00);      /* ±2000 °/s */
    imu_delay(1);
    writereg(GPIOC, GPIO_PIN_3, REG_GYRO_BANDWIDTH, 0x02);  /* ODR 400Hz / 带宽 116Hz */
    imu_delay(5);

    return _088_ok;
}

/* ==================== 读角速度（°/s） ==================== */
_088_t bmi088_read_anglespeed(_088_x_y_z_number_t *_088number)
{
    int16_t rawx, rawy, rawz;

    if (_088number == NULL) return zhizhen_error;           /* 空指针防御 */

    readxyz(GPIOC, GPIO_PIN_3, REG_GYRO_RATE_X, &rawx, &rawy, &rawz);   /* 陀螺仪挂在 CS1 */

    _088number->x = rawx / GYRO_LSB_PER_DPS;                /* 原始值 ÷ 系数 = °/s */
    _088number->y = rawy / GYRO_LSB_PER_DPS;
    _088number->z = rawz / GYRO_LSB_PER_DPS;

    return _088_ok;
}

/* ==================== 读加速度（g） ==================== */
_088_t bmi088_read_acceleration(_088_x_y_z_number_t *_088number)
{
    int16_t rawx, rawy, rawz;

    if (_088number == NULL) return zhizhen_error;           /* 空指针防御 */

    readxyz(GPIOC, GPIO_PIN_0, REG_ACCEL_X, &rawx, &rawy, &rawz);      /* 加速度计挂在 CS0 */

    _088number->x = rawx / ACCEL_LSB_PER_G;                 /* 原始值 ÷ 系数 = g */
    _088number->y = rawy / ACCEL_LSB_PER_G;
    _088number->z = rawz / ACCEL_LSB_PER_G;

    return _088_ok;
}
