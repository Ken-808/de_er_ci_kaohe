//
// bsp_config.h —— 全局可调参数集中在这里
// 这里只放"人想调"的参数；寄存器地址、协议常量留在各自驱动里
//

#ifndef CONFIG_H
#define CONFIG_H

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

#endif /* CONFIG_H */
