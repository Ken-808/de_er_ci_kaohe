//
// Created by chens on 2026/12/13.
//
// 参考来源：
//   · 寄存器地址/量程/带宽：Bosch BMI088 数据手册
//   · 初始化流程（软复位 → 读 ID → 量程/带宽 → 电源）：参考 trobot (https://github.com/lym12321/trobot)
//     bsp/src/imu.c 与 bsp/internal/bsp/bmi088_reg.h
//
#include "bsp_imu.h"
#include "spi.h"                    /* hspi2 */
#include "main.h"                   /* GPIO 宏 */

#include <string.h>

#include "bsp_config.h"                 /* CHANGE_HUANJING_MODE 等可调参数 */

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
#define REG_ACCEL_PWR_CONF      0x7C        /* 电源模式 */
#define REG_ACCEL_PWR_CTRL      0x7D        /* 三轴开关 */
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
/* dummy=0：陀螺仪，数据从 rx[1] 开始
   dummy=1：加速度计，按 BMI088 数据手册 6.1.2 读操作会先回一个 dummy 字节，数据从 rx[2] 开始 */
static void readxyz(GPIO_TypeDef *csport, uint16_t cspin, uint8_t startreg,
                    int16_t *rawx, int16_t *rawy, int16_t *rawz, uint8_t dummy)
{
    uint8_t tx[8] = {0};
    uint8_t rx[8] = {0};
    uint8_t n = dummy ? 8 : 7;
    uint8_t o = dummy ? 2 : 1;

    tx[0] = startreg | 0x80;                                /* 从起始寄存器开始连读 */

    HAL_GPIO_WritePin(csport, cspin, GPIO_PIN_RESET);       /* 选中 */
    HAL_SPI_TransmitReceive(&hspi2, tx, rx, n, IMU_SPI_TIMEOUT);
    HAL_GPIO_WritePin(csport, cspin, GPIO_PIN_SET);         /* 释放 */

    *rawx = (int16_t)((rx[o + 1] << 8) | rx[o]);            /* 小端：低字节在前 */
    *rawy = (int16_t)((rx[o + 3] << 8) | rx[o + 2]);
    *rawz = (int16_t)((rx[o + 5] << 8) | rx[o + 4]);
}

/* ==================== 读芯片 ID（自检） ==================== */
_088_t bmi088_read_ID(uint8_t *acc_id, uint8_t *gyro_id)
{
    if (acc_id == NULL || gyro_id == NULL)  return zhizhen_error;   /* 空指针防御 */

    (void)readreg(GPIOC, GPIO_PIN_0, REG_CHIPID);           /* dummy：上电后 accel 先从 I2C 切到 SPI，第一次读常无效 */
    *acc_id  = readreg(GPIOC, GPIO_PIN_0, REG_CHIPID);      /* CS0：加速度计 */
    *gyro_id = readreg(GPIOC, GPIO_PIN_3, REG_CHIPID);      /* CS1：陀螺仪 */

    if (*acc_id  != ID_ACCEL)  return ID_error;             /* 加速度计 ID 不对 */
    if (*gyro_id != ID_GYRO)   return ID_error;             /* 陀螺仪 ID 不对 */

    return _088_ok;
}

/* ==================== 初始化 ==================== */
int bmi088_init_stage = 0;      /* 调试：失败停在哪步（0=没失败, 1=预检ID, 2=复位后accel ID） */

_088_t bmi088_init(void)
{
    uint8_t acc_id = 0, gyro_id = 0;

    bmi088_init_stage = 0;
    imu_delay(20);                                            /* 等传感器上电稳定 */

    /* ---------- ① 自检：上电后第一次 SPI 读可能无效 → 最多试 3 次 ---------- *///超级无敌反复读id我就不信读不出来
    for (uint8_t i = 0; i < 3; i++)
    {
        (void)readreg(GPIOC, GPIO_PIN_0, REG_CHIPID);         /* dummy */
        acc_id  = readreg(GPIOC, GPIO_PIN_0, REG_CHIPID);     /* CS0：加速度计 */
        gyro_id = readreg(GPIOC, GPIO_PIN_3, REG_CHIPID);     /* CS1：陀螺仪 */
        if (acc_id == ID_ACCEL && gyro_id == ID_GYRO) break;
        imu_delay(10);
    }
    if (acc_id != ID_ACCEL || gyro_id != ID_GYRO)
    {
        bmi088_init_stage = 1;
        return ID_error;
    }

    /* ---------- ② 加速度计软复位（CS0 = PC0） ---------- */
    writereg(GPIOC, GPIO_PIN_0, REG_ACCEL_SOFTRESET, SOFTRESET_CMD);
    imu_delay(80);

    /* ---------- ③ 复位后再确认 accel ID（第一次读可能无效 → 最多试 3 次） ---------- */
    uint8_t spishifofuweihao = 0;
    for (uint8_t i = 0; i < 3; i++)
    {
        (void)readreg(GPIOC, GPIO_PIN_0, REG_CHIPID);         /* dummy */
        spishifofuweihao = readreg(GPIOC, GPIO_PIN_0, REG_CHIPID);
        if (spishifofuweihao == ID_ACCEL) break;
        imu_delay(10);
    }
    if (spishifofuweihao != ID_ACCEL)
    {
        bmi088_init_stage = 2;
        return ID_error;
    }

    /* ---------- ③ 陀螺仪软复位（CS1 = PC3） ---------- */
    writereg(GPIOC, GPIO_PIN_3, REG_GYRO_SOFTRESET, SOFTRESET_CMD);
    imu_delay(30);                                            /* 陀螺仪复位 30ms */

    /* ---------- ④ 加速度计电源：active 模式 + 打开三轴 ---------- */
    writereg(GPIOC, GPIO_PIN_0, REG_ACCEL_PWR_CONF, 0x00);   /* active（复位后默认 suspend）*/
    imu_delay(1);
    writereg(GPIOC, GPIO_PIN_0, REG_ACCEL_PWR_CTRL, 0x04);   /* 打开加速度计 */
    imu_delay(5);

    /* ---------- ⑤ 加速度计：±6g，正常模式 400Hz ---------- */
    writereg(GPIOC, GPIO_PIN_0, REG_ACCEL_RANGE, 0x01);     /* ±6g */
    imu_delay(1);
    writereg(GPIOC, GPIO_PIN_0, REG_ACCEL_CONF, 0xAA);      /* bit7=1 | normal | 400Hz */
    imu_delay(5);

    /* ---------- ⑥ 陀螺仪：±2000 °/s，ODR 1000Hz / 带宽 116Hz ---------- */
    writereg(GPIOC, GPIO_PIN_3, REG_GYRO_RANGE, 0x00);      /* ±2000 °/s */
    imu_delay(1);
    writereg(GPIOC, GPIO_PIN_3, REG_GYRO_BANDWIDTH, 0x82);  /* bit7=1 | 0x02 (1000Hz ODR / 116Hz BW) */
    imu_delay(5);

    return _088_ok;
}

/* ==================== 读角速度（°/s） ==================== */
_088_t bmi088_read_anglespeed(_088_x_y_z_number_t *_088number)
{
    int16_t rawx, rawy, rawz;

    if (_088number == NULL) return zhizhen_error;           /* 空指针防御 */

    readxyz(GPIOC, GPIO_PIN_3, REG_GYRO_RATE_X, &rawx, &rawy, &rawz, 0);   /* 陀螺仪挂在 CS1（无 dummy） */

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

    readxyz(GPIOC, GPIO_PIN_0, REG_ACCEL_X, &rawx, &rawy, &rawz, 1);      /* 加速度计挂在 CS0（要 dummy） */

    _088number->x = rawx / ACCEL_LSB_PER_G;                 /* 原始值 ÷ 系数 = g */
    _088number->y = rawy / ACCEL_LSB_PER_G;
    _088number->z = rawz / ACCEL_LSB_PER_G;

    return _088_ok;
}
