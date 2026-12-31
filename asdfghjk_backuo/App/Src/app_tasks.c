//
// app_tasks.c —— 应用层任务
// 原来写在 Core/Src/freertos.c 的 USER CODE 里，现在搬到这里。
//
// 参考来源：
//   · 任务组织方式参考本人 F103 工程 Core/Src/freertos.c
//

#include "app_tasks.h"

#include "FreeRTOS.h"
#include "task.h"
#include "cmsis_os2.h"
#include "queue.h"

#include <stdio.h>
#include <stdlib.h>

#include "app_params.h"
#include "usart.h"
#include "fdcan.h"
#include "bsp_config.h"
#include "bsp_dma.h"
#include "bsp_uart_msg.h"
#include "bsp_uart.h"
#include "bsp_imu.h"
#include "bsp_led.h"
#include "easyflash.h"
#include "bsp_can.h"
#include "motor.h"
#include "pid.h"
#include "rc.h"
#include "ins.h"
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
static pid_t   speed_pid;        /* 速度环 PID（motor1） */
static pid_t   angle_pid;        /* 角度环 PID（motor1） */
static pid_t   speed_pid2;       /* 2 号电机的速度环 PID（独立对象，和 motor1 互不干扰） */
static pid_t   angle_pid2;       /* 2 号电机的角度环 PID（独立对象） */
int            SHUZI = 0;        /* 遥控器给的目标转速（rpm） */
/* ==================== 串口发送队列 ==================== */
static QueueHandle_t usart_tx_t_queue = NULL;

/* 每轮打印的"放行标志"：0 = 可以发（真），1 = 本轮已发（假）—— 取值约定和 _088_ok 一致 */
static volatile uint8_t AGL_flag = 0;
static volatile uint8_t ACC_flag = 0;//这俩让我给全整一行了,后面算出欧拉角了之后甚至这俩已经不显示了
static volatile uint8_t m1_flag  = 0;
static volatile uint8_t m2_flag  = 0;//没第二个电机,有了就直接在打印后面加就行,对了,打印有返回值,直接当条件
static volatile uint8_t rc_flag  = 0;
/* ==================== 任务函数声明 ==================== */
static void vtaskusart1_rx_task(void *argument);
static void v_taskcan_tx(void *argument);
static void v_taskcan_rx(void *argument);
static void v_taskspi6(void *argument);
static void v_taskspi2(void *argument);
static void v_usart1_tx_task(void *argument);

void app_rtos_init(void)
{
  if (!motor_init(&motor1, &hfdcan1, MOTOR1_ID, MOTOR1_MODEL)) { for (;;) { } }   /* 1 号电机：CAN1（反馈 0x20B），型号/ID 见 bsp_config.h */
  if (!motor_init(&motor2, &hfdcan2, MOTOR2_ID, MOTOR2_MODEL)) { for (;;) { } }   /* 2 号电机：CAN2（想换回来就对调两行） */

  /* 速度环 PID 参数（目标/反馈都是 rpm，输出是电流指令 ±16384） */
  speed_pid.Kp         = 5.0f;
  speed_pid.Ki         = 10.0f;      /* I = 0 → 只用 P */
  speed_pid.Kd         = 2.5f*0.002;      /* D = 0 */
  speed_pid.leijidemax = 5000.0f;
  speed_pid.outputmax  = 16384.0f;
  speed_pid.leiji      = 0.0f;
  speed_pid.error      = 0.0f;
  speed_pid.last_error = 0.0f;

  /* 角度环 PID 参数（考古第一轮考核的参数，单位/量程按实际再调） */
  angle_pid.Kp         = 20.0f;
  angle_pid.Ki         = 0.006f;
  angle_pid.Kd         = 1.6f;
  angle_pid.leijidemax = 700.0f;
  angle_pid.outputmax  = 999.0f;
  angle_pid.leiji      = 0.0f;
  angle_pid.error      = 0.0f;
  angle_pid.angle      = 0.0f;

  /* 2 号电机的 PID：初值照抄 1 号（结构体赋值 = 各自独立的一份） */
  speed_pid2 = speed_pid;
  angle_pid2 = angle_pid;

    usart_tx_t_queue = xQueueCreate(UART1_TX_QUEUE_DEPTH, sizeof(usart_tx_t));   /* 串口发送队列（深度见 bsp_config.h） */
    if (usart_tx_t_queue == NULL) { for (;;) { } }            /* 创建失败就死机，方便调试 */

    app_params_init(&speed_pid, &angle_pid, usart_tx_t_queue);   /* 7.5 串口参数管理：注册 PID 参数 + 回复队列 */

    BaseType_t ok1 = xTaskCreate(vtaskusart1_rx_task, "usart1_rx", 128,  NULL, 2, &htaskusart1_rx);
    BaseType_t ok2 = xTaskCreate(v_taskcan_tx,        "can_tx",    1280, NULL, 3, &h_taskcan_tx);
    BaseType_t ok3 = xTaskCreate(v_taskcan_rx,        "can_rx",    280,  NULL, 4, &h_taskcan_rx);
    BaseType_t ok4 = xTaskCreate(v_taskspi6,          "spi6",      280,  NULL, 5, &h_taskspi6);
    BaseType_t ok5 = xTaskCreate(v_taskspi2,          "spi2",      384,  NULL, 6, &h_taskspi2);
    BaseType_t ok6 = xTaskCreate(v_usart1_tx_task,    "usart1_tx", 384,  NULL, 7, &h_usart1_tx);

    if (ok1 != pdPASS || ok2 != pdPASS || ok3 != pdPASS ||
        ok4 != pdPASS || ok5 != pdPASS || ok6 != pdPASS)
    {                                                          /* //加新任务就加一个ok,任一任务创建失败 → 闪灯报警 */
        for (;;) { HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_0); osDelay(100); }//我板载led寄了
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
      app_cmd_handle((char *)receive);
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
      {
        usart_tx_t msg;
        if (m1_flag==0){
          msg.len=snprintf((char*)msg.data,UART1_TX_SIZE,"M1:%hu,%hd,%hd,%hu\n",motor1.angle,motor1.speed,motor1.current,motor1.temp);   /* FireWater 4 通道 */
          if (xQueueSend(usart_tx_t_queue,&msg,0) == pdPASS) m1_flag = 1;
        }
      }

      if (motor2.online)
      {
        usart_tx_t msg;
        if (m2_flag==0){
          msg.len=snprintf((char*)msg.data,UART1_TX_SIZE,"M2:%hu,%hd,%hd,%hu\n",motor2.angle,motor2.speed,motor2.current,motor2.temp);   /* FireWater 4 通道 */
          if (xQueueSend(usart_tx_t_queue,&msg,0) == pdPASS) m2_flag = 1;
        }
      }

      /* ---------------- 遥控器 ---------------- */
      rc_check_timeout(&rc);
      if (rc.online && rc.s1 == 2)              /* 拨杆使能：s1 拨到下（2）才算目标 */
      {
        float s = rc_stick(rc.ch[3]);           /* 左摇杆竖直 → -1~+1（rc_stick 里已含死区） */
        SHUZI = (int)(s * RC_STICK_MAX_RPM);    /* 满杆 = RC_STICK_MAX_RPM（定义在 rc.h） */
      }
      else
      {
        SHUZI = 0;                              /* 断联 / 未使能 → 目标 0 */
      }

      if (rc_flag == 0)                         /* 每 20ms 打印一行 */
      {
        usart_tx_t msg;
        msg.len = snprintf((char *)msg.data, UART1_TX_SIZE,
                           "rc %hu,%hu,%hu,%hu s1=%u s2=%u on=%d\n ",
                           rc.ch[0], rc.ch[1], rc.ch[2], rc.ch[3],
                           rc.s1, rc.s2, (int)rc.online);
        if (xQueueSend(usart_tx_t_queue, &msg, 0) == pdPASS) rc_flag = 1;
      }

      osDelay(1);
    }
  }
  /////////////////////////////////////////////////////////////////////////////////
  /* （“超级发送”）：目标速度 / 控制输出 / 设备在线*/
  static void app_status_send(int target, int16_t cmd)
  {
    static uint32_t last_ms = 0;
    usart_tx_t msg;
    uint32_t now = HAL_GetTick();

    if ((now - last_ms) < 2000U) return;    /* 2000ms 一帧 */
    last_ms = now;

    msg.len = snprintf((char *)msg.data, UART1_TX_SIZE,
                       "targt=%d,spd=%d,cmd=%d,在线=%d,遥控=%d,si=%d\n",
                       target,                  /* 目标速度 */
                       (int)motor1.speed,       /* 实际速度 */
                       (int)cmd,                /* 控制输出 */
                       (int)motor1.online,      /* 电机在线 */
                       (int)rc.online,          /* 遥控器在线 */
                       (int)rc.s1);             /* 使能拨杆档位 */
    (void)xQueueSend(usart_tx_t_queue, &msg, 0);
  }

  /////////////////////////////////////////////////////////////////////////////////
  static  void v_taskcan_tx(void *argument)
  {
    (void)argument;

    for (;;)
    {
      int16_t cmd = 0;
      int16_t cmd2 = 0;

      /* 拨杆使能：左拨杆 s1 拨到下（2）才使能电机；其他档位不使能 */
      if (rc.s1 == 2)
      {
        if (motor1.online)
        {///////这是演示的,要用什么直接改SHUZI为想要的,默认是左摇杆,加电机直接if(motor2.online)
          /* 按键按住 = 速度环：目标 SHUZI(rpm)，反馈 motor1.speed(rpm)，1ms 周期 */
          if (SWITCHMODE() == GPIO_PIN_RESET)
          {
            cmd = Calc_SpeedPID(&speed_pid, (float)SHUZI ,(float)motor1.speed, 0.001f);
          }
          /* 按键松开 = 角度环（位置闭环）：目标角 shuzi(度)，反馈电机机械角(0~8191→0~360°)，
             微分用电机角速度（rpm→°/s） */
          else
          {
            float angle_deg = (float)motor1.angle * (360.0f / 8192.0f);
            cmd = Calc_AnglePID(&angle_pid, (float)SHUZI, angle_deg,
                                (float)motor1.speed * 6.0f, 0.001f);
          }
        }
        /* 电机离线 → cmd 保持 0，不给电流 */

        
        if (motor2.online)
        {
          if (SWITCHMODE() == GPIO_PIN_RESET)
          {
            cmd2 = Calc_SpeedPID(&speed_pid2, (float)SHUZI, (float)motor2.speed, 0.001f);
          }
          else
          {
            float angle_deg2 = (float)motor2.angle * (360.0f / 8192.0f);
            cmd2 = Calc_AnglePID(&angle_pid2, (float)SHUZI, angle_deg2,
                                 (float)motor2.speed * 6.0f, 0.001f);
          }
        }
      }
      else
      {
        /* 没使能：清掉残留的目标值 / PID 积分，防止一使能直接起飞 */
        SHUZI = 0;                /* 遥控器目标 */
        cmd   = 0;
        cmd2  = 0;
        speed_pid.leiji  = 0.0f;
        angle_pid.leiji  = 0.0f;
        speed_pid2.leiji = 0.0f;
        angle_pid2.leiji = 0.0f;
      }

      motor_send_current(&motor1, cmd);   /* 用 motor1 自己的 ctrl_id / slot 发电流 */
      motor_send_current(&motor2, cmd2);
      app_status_send(SHUZI, cmd);        /* 6.5 状态输出（20ms 一帧） */

      osDelay(1);
    }
  }
  /////////////////////////////////////////////////////////////////////////////////
  static  void v_taskspi2(void *argument)
  {
    (void)argument;


    easyflash_init();
    app_params_load();          /* 7.5：把 ENV 里存的 PID 参数读回运行时 */

    /* 初始化 BMI088（用 osDelay，必须在任务里调；失败就打印原因后停住） */
    {
      _088_t imu_ret = bmi088_init();
      if (imu_ret != _088_ok)
      {
        uint8_t imu_a = 0, imu_g = 0;
        usart_tx_t msg;
        bmi088_read_ID(&imu_a, &imu_g);
        msg.len = snprintf((char *)msg.data, UART1_TX_SIZE,
                           "imu init err=%d st=%d acc=%u gyro=%u\n ",
                           (int)imu_ret, bmi088_init_stage, imu_a, imu_g);
        while (xQueueSend(usart_tx_t_queue, &msg, 0) != pdPASS) osDelay(1);
        for (;;) { osDelay(1000); }
      }
    }

    ins_init(); //zhelimian has a o88init,w really pa ta gei motor fly le                                /* 姿态解算内部状态（四元数置单位） */
    ins_calibrate();                            /* 上电静止 2s：陀螺零偏校准 + 重力初始化姿态（期间别动板子） */

    TickType_t last_wake = xTaskGetTickCount();  /* vTaskDelayUntil 基准时刻 */

    for (;;)
    {
      usart_tx_t msg;


      ins_update();

      if (AGL_flag == 0)
      {
        /* 一帧 3 通道（FireWater）：欧拉角 roll, pitch, yaw（单位 °） */
        ins_data_t *ins = ins_data();
        msg.len=snprintf((char*)msg.data,UART1_TX_SIZE,"EUL:%.2lf,%.2lf,%.2lf\n",ins->roll,ins->pitch,ins->yaw);
        if (xQueueSend(usart_tx_t_queue,&msg,0) == pdPASS) AGL_flag = 1;
      }

      vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(1));
    }
  }
  /////////////////////////////////////////////////////////////////////////////////
  static  void v_taskspi6(void *argument)
  {
    (void)argument;

    for (;;)
    {
      //bsp_led_set(0xFF, 0xFF, 0xFF);//反汇编之后还没试过,我灯寄了
      osDelay(500);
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
            bsp_uart_tx_ready() &&
            (xTaskGetTickCount() - last_reset) >= pdMS_TO_TICKS(20)&&asdfghjk==1)
        {
         //AGL_flag = 0;          /* 0 = 可以发（真） */
         //ACC_flag = 0;
         m1_flag = 0;
          m2_flag=0;
         rc_flag = 0;
          last_reset = xTaskGetTickCount();
        }
        osDelay(1);          /* 队列空 或 上一次 DMA 还没发完 → 让出 CPU 1ms */
      } else HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_0);


      osDelay(1);
    }
  }
  /////////////////////////////////////////////////////////////////////////////////
