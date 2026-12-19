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

#include "usart.h"
#include "fdcan.h"
#include "bsp_config.h"
#include "bsp_dma.h"
#include "bsp_uart_msg.h"
#include "bsp_uart.h"
#include "bsp_imu.h"
#include "bsp_can.h"

/* ==================== 任务句柄 ==================== */
static TaskHandle_t htaskusart1_rx = NULL;
static TaskHandle_t h_taskcan_tx = NULL;
static TaskHandle_t h_taskcan_rx = NULL;
static TaskHandle_t h_taskspi6 = NULL;
static TaskHandle_t h_taskspi2 = NULL;
static TaskHandle_t h_usart1_tx = NULL;

/* ==================== 串口发送队列 ==================== */
static QueueHandle_t usart_tx_t_queue = NULL;

/* 每轮打印的"放行标志"：0 = 可以发（真），1 = 本轮已发（假）—— 取值约定和 _088_ok 一致 */
static volatile uint8_t AGL_flag = 0;
static volatile uint8_t ACC_flag = 0;

/* ==================== 任务函数声明 ==================== */
static void vtaskusart1_rx_task(void *argument);
static void v_taskcan_tx(void *argument);
static void v_taskcan_rx(void *argument);
static void v_taskspi6(void *argument);
static void v_taskspi2(void *argument);
static void v_usart1_tx_task(void *argument);

void app_rtos_init(void)
{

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
    osDelay(3);






  }
}
  /////////////////////////////////////////////////////////////////////////////////
  static  void v_taskcan_rx(void *argument)
  {
    (void)argument;







    for (;;)
    {
      osDelay(1);
    }
  }
  /////////////////////////////////////////////////////////////////////////////////
  static  void v_taskcan_tx(void *argument)
  {
    (void)argument;

    uint8_t txData[8] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};


    for (;;)
    {

      if (a(0x123,txData,sizeof(txData),&hfdcan1)== HAL_OK)
    {
        /* 发出去就翻灯，方便看 */
    }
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
      int asdfghjk=0;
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
      osDelay(1);
    }
  }
  /////////////////////////////////////////////////////////////////////////////////
