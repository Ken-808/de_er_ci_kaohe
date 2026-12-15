/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "FreeRTOS.h"
#include "cmsis_os2.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include "usart.h"
#include "T_or_R_DMA.h"
#include "DuiLie_struct_version.h"
#include "queue.h"
#include "usart1_data_writing.h"
#include "bmi_shuzishuzi.h"
#include "can_tx_rx.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
//这个文件是ai从它上下文打复刻的,所以可能是最好的部分了
TaskHandle_t htaskusart1_rx = NULL;
TaskHandle_t h_taskcan_tx = NULL;
TaskHandle_t h_taskcan_rx = NULL;
TaskHandle_t h_taskspi6 = NULL;
TaskHandle_t h_taskspi2 = NULL;
TaskHandle_t h_usart1_tx = NULL;
QueueHandle_t usart_tx_t_queue = NULL;

/* 每轮打印的"放行标志"：0 = 可以发（真），1 = 本轮已发（假）—— 取值约定和 _088_ok 一致 */
static volatile uint8_t AGL_flag = 0;
static volatile uint8_t ACC_flag = 0;
/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

static void vtaskusart1_rx_task(void *argument);
static void v_taskcan_tx(void *argument);
static void v_taskcan_rx(void *argument);
static void v_taskspi6(void *argument);
static void v_taskspi2(void *argument);
static void v_usart1_tx_task(void *argument);
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */
  usart_tx_t_queue = xQueueCreate(UART1_TX_QUEUE_DEPTH, sizeof(usart_tx_t));   /* 串口发送队列（深度见 config.h） */
  if (usart_tx_t_queue == NULL) { for (;;) { } }            /* 创建失败就死机，方便调试 */
  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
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
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartDefaultTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */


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
      HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_0);   /* 发出去就翻灯，方便看 */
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
  /*static  void vtaskusart1_rx_task(void *argument)
  {
    (void)argument;
    for (;;)
    {

    }
  }*/
  /////////////////////////////////////////////////////////////////////////////////

/* USER CODE END Application */

