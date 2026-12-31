//
// bsp_config.h —— 全局可调参数集中在这里
// 这里只放"人想调"的参数；寄存器地址、协议常量留在各自驱动里
//

#ifndef CONFIG_H
#define CONFIG_H

#include "main.h"               /* GPIOA / GPIO_PIN_15 / HAL_GPIO_ReadPin */
#include "motor.h"              /* motor_model_t（MOTOR_MODEL_GM6020 等） */

/* ==================== 用户按键（SWITCHMODE） ==================== */
/* 板上用户按键：PA15（上拉输入，按下一般为低电平）。换按键只改这两行 */
#define SWITCHMODE_PORT         GPIOA
#define SWITCHMODE_PIN          GPIO_PIN_15
#define SWITCHMODE()            HAL_GPIO_ReadPin(SWITCHMODE_PORT, SWITCHMODE_PIN)

/* ==================== 运行环境（编译期选择） ==================== */
/* 1 = FreeRTOS 环境：延时用 osDelay，会主动让出 CPU
   0 = 裸机环境    ：延时用 HAL_Delay，自旋等待
   ⚠️ 选 1 时，bmi088_init() 只能在【任务里】调用，
      不能在 osKernelStart() 之前调（那时 osDelay 不可用）。                */
#define CHANGE_HUANJING_MODE    1

/* ==================== USART1 DMA 缓冲区 ==================== */
#define UART1_RX_SIZE           128     /* 接收缓冲（字节） */
#define UART1_TX_SIZE           64      /* 发送缓冲（字节），必须 >= usart_tx_t.data 大小（6 通道 FireWater 一帧最长 ~49 字节） */

/* ==================== USART1 发送队列 ==================== */
#define UART1_TX_QUEUE_DEPTH    8       /* 队列深度（条） */

/* ==================== CAN 过滤器 ==================== */
#define CAN_FILTER_ID           0x000   /* 要匹配的 ID（掩码为 0 时无意义） */
#define CAN_FILTER_MASK         0x000   /* 掩码：0x000 = 不过滤，全收 */

/* ==================== WS2812（SPI6） ==================== */
#define SPI6_TX_SIZE            9       /* WS2812 一帧 9 字节（RAM_D3 的 DMA 缓冲大小） */
#define LED_BRIGHTNESS          0.3f    /* LED 亮度系数（0.0 ~ 1.0），乘在每个 RGB 通道上 */

/* ==================== 蜂鸣器提示音（OK 回复时响一声） ==================== */
#define BUZZER_BEEP_DUTY        500     /* 占空比（0~999，对应 TIM12 ARR=999） */
#define BUZZER_BEEP_MS          200     /* 响的时长（毫秒） */

/* ==================== 遥控器参数 ==================== */
#define RC_STICK_DEADZONE       0.05f   /* 摇杆中位死区：|v| < 该值 → 0（rc_stick() 里处理）*/
#define RC_STICK_MAX_RPM        300.0f  /* 满杆对应的目标转速（rpm，SHUZI = s * 该值）*/
#define RC_OFFLINE_MS           100     /* 超过这么久没收到 DBUS 帧 → online = false */

/* ==================== 电机 ==================== */
#define MOTOR_OFFLINE_MS        100     /* 超过这么久没收到反馈 → online = false */

/* 电机定义：型号 + ID。motor_resolve() 会把它们算成 控制帧 / 反馈帧 / 槽位
   换电机只改这里（想换协议：在你自己文件里写一个同名 motor_resolve()，不加 __weak 就行）*/
#define MOTOR1_MODEL            MOTOR_MODEL_GM6020
#define MOTOR1_ID               1       /* GM6020 的 ID（1~7）*/
#define MOTOR2_MODEL            MOTOR_MODEL_GM6020
#define MOTOR2_ID               2       /* 2 号电机用不到就随便填 */

/* ==================== 姿态解算（ins） ==================== */
#define INS_KP                  0.8f    /* Mahony 加速度计比例增益（越大收敛越快、越受振动影响）*/
#define INS_GYRO_ACC_LPF        0.3f    /* 角加速度低通系数（0~1）*/
#define INS_CALI_MS             2000    /* 上电静止校准时长（毫秒）*/

#endif /* CONFIG_H */
