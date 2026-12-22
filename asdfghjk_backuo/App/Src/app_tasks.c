//
// app_tasks.c —— 应用层任务
// 原来写在 Core/Src/freertos.c 的 USER CODE 里，现在搬到这里。
//

#include "app_tasks.h"

#include "FreeRTOS.h"
#include "task.h"
#include "cmsis_os2.h"
#include "queue.h"

#include <stdio.h>
#include <stdlib.h>

#include "usart.h"
#include "fdcan.h"
#include "bsp_config.h"
#include "bsp_dma.h"
#include "bsp_uart_msg.h"
#include "bsp_uart.h"
#include "bsp_imu.h"
#include "bsp_can.h"
#include "motor.h"
#include "pid.h"
#include "tim.h"
/* ==================== 任务句柄 ==================== */
static TaskHandle_t htaskusart1_rx = NULL;
static TaskHandle_t h_taskcan_tx = NULL;
static TaskHandle_t h_taskcan_rx = NULL;
static TaskHandle_t h_taskspi6 = NULL;
static TaskHandle_t h_taskspi2 = NULL;
static TaskHandle_t h_usart1_tx = NULL;
//电机加这里//还要在can rx里加超市检测//chuanko要加标识不然会爆
static motor_t motor1;
static motor_t motor2;
static pid_t   speed_pid;        /* 速度环 PID */
/* ==================== 串口发送队列 ==================== */
static QueueHandle_t usart_tx_t_queue = NULL;

/* 每轮打印的"放行标志"：0 = 可以发（真），1 = 本轮已发（假）—— 取值约定和 _088_ok 一致 */
static volatile uint8_t AGL_flag = 0;
static volatile uint8_t ACC_flag = 0;
static volatile uint8_t m1_flag  = 0;
static volatile uint8_t m2_flag  = 0;
/* ==================== 任务函数声明 ==================== */
static void vtaskusart1_rx_task(void *argument);
static void v_taskcan_tx(void *argument);
static void v_taskcan_rx(void *argument);
static void v_taskspi6(void *argument);
static void v_taskspi2(void *argument);
static void v_usart1_tx_task(void *argument);

void app_rtos_init(void)
{
  if (!motor_init(&motor1, 0x200, 0x201)) { for (;;) { } }   /* 1 号 M3508 */
  if (!motor_init(&motor2, 0x200, 0x202)) { for (;;) { } }   /* 2 号 M3508 */

  /* 速度环 PID 参数（目标/反馈都是 rpm，输出是电流指令 ±16384） */
  speed_pid.Kp         = 20.0f;
  speed_pid.Ki         = 0.0f;      /* I = 0 → 只用 P */
  speed_pid.Kd         = 0.0f;      /* D = 0 */
  speed_pid.leijidemax = 5000.0f;
  speed_pid.outputmax  = 16384.0f;
  speed_pid.leiji      = 0.0f;
  speed_pid.error      = 0.0f;
  speed_pid.last_error = 0.0f;

    usart_tx_t_queue = xQueueCreate(UART1_TX_QUEUE_DEPTH, sizeof(usart_tx_t));   /* 串口发送队列（深度见 bsp_config.h） */
    if (usart_tx_t_queue == NULL) { for (;;) { } }            /* 创建失败就死机，方便调试 */

    BaseType_t ok1 = xTaskCreate(vtaskusart1_rx_task, "usart1_rx", 128,  NULL, 2, &htaskusart1_rx);
    BaseType_t ok2 = xTaskCreate(v_taskcan_tx,        "can_tx",    1280, NULL, 3, &h_taskcan_tx);
    BaseType_t ok3 = xTaskCreate(v_taskcan_rx,        "can_rx",    280,  NULL, 4, &h_taskcan_rx);
    BaseType_t ok4 = xTaskCreate(v_taskspi6,          "spi6",      280,  NULL, 5, &h_taskspi6);
    BaseType_t ok5 = xTaskCreate(v_taskspi2,          "spi2",      384,  NULL, 6, &h_taskspi2);
    BaseType_t ok6 = xTaskCreate(v_usart1_tx_task,    "usart1_tx", 384,  NULL, 7, &h_usart1_tx);

    if (ok1 != pdPASS || ok2 != pdPASS || ok3 != pdPASS ||
        ok4 != pdPASS || ok5 != pdPASS || ok6 != pdPASS)
    {                                                          /* 任一任务创建失败 → 闪灯报警 */
        for (;;) { HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_0); osDelay(100); }
    }
}

/* ==================== 任务实现 ==================== */

static  void vtaskusart1_rx_task(void *argument)
{
  (void)argument;
  for (;;)
  {
    if (done == 1)
    {
      done = 0;
      shuzi = atoi((char *)&receive[2]);


    }

    osDelay(3);
  }
}
  /////////////////////////////////////////////////////////////////////////////////
  static  void v_taskcan_rx(void *argument)
  {
    (void)argument;






 
    for (;;)
    {
      motor_check_timeout(&motor2);
      motor_check_timeout(&motor1);
      if (motor1.online)
      {usart_tx_t msg;
        msg.len=snprintf((char*)msg.data,UART1_TX_SIZE,"m1.a=%hu,s=%hd,c=%hd,t=%hu\n ",motor1.angle,motor1.speed,motor1.current,motor1.temp);
        if (xQueueSend(usart_tx_t_queue,&msg,0) == pdPASS) m1_flag = 1;
      }
      osDelay(1);
    }
  }
  /////////////////////////////////////////////////////////////////////////////////
  static  void v_taskcan_tx(void *argument)
  {
    (void)argument;

    for (;;)
    {
      int16_t cmd = 0;

      if (motor1.online)
      {
        /* 速度环：目标 shuzi(rpm)，反馈 motor1.speed(rpm)，1ms 周期 */
        cmd = Calc_SpeedPID(&speed_pid, (float)shuzi, (float)motor1.speed, 0.001f);
      }
      /* 电机离线 → cmd 保持 0，不给电流 */

      dji_send_current(0x200, cmd, 0, 0, 0);   /* 1 号电机：0x200 帧第 0 槽 */

      osDelay(1);
    }
  }
  /////////////////////////////////////////////////////////////////////////////////
  static  void v_taskspi2(void *argument)
  {
    (void)argument;
    _088_x_y_z_number_t _088AGLnumber;          /* 角速度专用 */
    _088_x_y_z_number_t _088ACCnumber;          /* 加速度专用 */

    for (;;)
    {
      usart_tx_t msg;

      /* 读数：每次都读，不受 flag 影响 */
      if (bmi088_read_anglespeed(&_088AGLnumber) == _088_ok)
      {
        if (AGL_flag == 0)
        {
          msg.len=snprintf((char*)msg.data,UART1_TX_SIZE,"AGL.x=%.2lf,y=%.2lf,z=%.2lf\n ",_088AGLnumber.x,_088AGLnumber.y,_088AGLnumber.z);
          if (xQueueSend(usart_tx_t_queue,&msg,0) == pdPASS) AGL_flag = 1;
        }
      }

      if (bmi088_read_acceleration(&_088ACCnumber) == _088_ok)
      {
        if (ACC_flag == 0)
        {
          msg.len=snprintf((char*)msg.data,UART1_TX_SIZE,"ACC.x=%.2lf,y=%.2lf,z=%.2lf\n ",_088ACCnumber.x,_088ACCnumber.y,_088ACCnumber.z);
          if (xQueueSend(usart_tx_t_queue,&msg,0) == pdPASS) ACC_flag = 1;
        }
      }

      osDelay(1);
    }
  }
  /////////////////////////////////////////////////////////////////////////////////
  static  void v_taskspi6(void *argument)
  {
    (void)argument;

    /* 新灯到了以后在这里写：
       · 填 spi6_color
       · 调编码函数生成 spi6_tx_buf[9]
       · HAL_SPI_Transmit_DMA(&hspi6, spi6_tx_buf, 9)
       · osDelay(500) 作为复位时间
    */

    for (;;)
    {
      osDelay(500);       /* 空任务也要有阻塞点，否则独占总 CPU */
    }
  }
  /////////////////////////////////////////////////////////////////////////////////
  static  void v_usart1_tx_task(void *argument)
  {
    (void)argument;
    TickType_t last_reset = xTaskGetTickCount();       /* 上一轮放行的时刻 */
      int asdfghjk=1;
    for (;;)
    {

      if (writingdma(usart_tx_t_queue, uart1_tx_buf) != pdPASS)//根据需要改宏定义长度或者直接<<>>
      {
        
        if (uxQueueMessagesWaiting(usart_tx_t_queue) == 0 &&
            huart1.gState == HAL_UART_STATE_READY &&
            (xTaskGetTickCount() - last_reset) >= pdMS_TO_TICKS(20)&&asdfghjk==1)
        {
          AGL_flag = 0;          /* 0 = 可以发（真） */
          ACC_flag = 0;
          last_reset = xTaskGetTickCount();
        }
        osDelay(1);          /* 队列空 或 上一次 DMA 还没发完 → 让出 CPU 1ms */
      } else HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_0);
      /* __HAL_TIM_SET_COMPARE(&htim12, TIM_CHANNEL_2, shuzi); */  /* 蜂鸣器先注释，shuzi 现在给速度环用 */

      osDelay(1);
    }
  }
  /////////////////////////////////////////////////////////////////////////////////
