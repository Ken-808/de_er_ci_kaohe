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
TaskHandle_t htaskusart1_rx = NULL;
TaskHandle_t h_taskcan_tx = NULL;
TaskHandle_t h_taskcan_rx = NULL;
TaskHandle_t h_taskspi6 = NULL;
TaskHandle_t h_taskspi2 = NULL;
TaskHandle_t h_usart1_tx = NULL;
QueueHandle_t usart_tx_t_queue = NULL;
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
  usart_tx_t_queue = xQueueCreate(8, sizeof(usart_tx_t));   /* 串口发送队列，深度 8 */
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
    for (;;)
    {
      osDelay(1);
    }
  }
  /////////////////////////////////////////////////////////////////////////////////
  static  void v_taskspi2(void *argument)
  {
    (void)argument;
    for (;;)
    {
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

    for (;;)
    {usart_tx_t msg;
      msg.len=snprintf(msg.data,UART1_TX_SIZE,"aaaaaaaa");
      xQueueSend(usart_tx_t_queue,&msg,0);
      if (writingdma(usart_tx_t_queue, uart1_tx_buf) != pdPASS)//根据需要改宏定义长度或者直接<<>>
      {
        osDelay(1);          /* 队列空 或 上一次 DMA 还没发完 → 让出 CPU 1ms */
      }  osDelay(1);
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

