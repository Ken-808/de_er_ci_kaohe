# de_er_ci_kaohe

电控组二阶段考核 —— **DM-MC02（喵板，STM32H723VGT6）开发框架实践**。

按 `BSP`（板级驱动）/ `Devices`（设备驱动、算法组件）/ `App`（上层应用）三层组织的 STM32 + FreeRTOS 工程。
工程文件在仓库的 `asdfghjk_backuo/` 目录下。

---

## 一、目录结构

```
asdfghjk_backuo/
├── App/
│   ├── Inc/app_tasks.h
│   └── Src/app_tasks.c        # 应用层：6 个 FreeRTOS 任务、速度环、调试打印
├── BSP/                        # 板级驱动（和板子强相关、上层无关）
│   ├── Inc/
│   │   ├── bsp_config.h       # ★ 全局可调参数（见第四节）
│   │   ├── bsp_can.h          # FDCAN 收发 + 接收路由表
│   │   ├── bsp_uart.h         # USART1 队列发送 + 中断接收（'!' 分帧）
│   │   ├── bsp_imu.h          # BMI088（SPI2）
│   │   ├── bsp_dma.h          # DMA 缓冲区（RAM_D1 / RAM_D3）
│   │   ├── bsp_uart_msg.h     # 发送队列元素类型
│   │   └── pid.h              # PID 算法组件
│   └── Src/                   # 对应 .c
├── Devices/                    # 设备驱动 / 功能组件
│   ├── Inc/{motor.h, rc.h, ins.h}
│   └── Src/{motor.c, rc.c, ins.c}
├── Core/                       # STM32CubeMX 生成（main.c / 外设初始化 / FreeRTOS 配置）
├── Drivers/ Middlewares/       # ST 的 HAL 库、FreeRTOS
├── cmake/                      # 工具链文件（gcc-arm-none-eabi.cmake）
├── CMakeLists.txt              # ★ 用户维护的构建脚本
├── CMakePresets.json           # Debug / Release
├── asdfghjk.ioc                # STM32CubeMX 工程
└── STM32H723xG_flash.ld        # 链接脚本（含 .dma_buffers / .dma_buffers_d3）
```

---

## 二、开发环境

| 工具 | 版本 |
|---|---|
| STM32CubeMX | 6.18.1 |
| STM32CubeCLT | 1.22.0（CMake + Ninja + arm-none-eabi-gcc 14.3.1）|
| IDE | CLion（使用 CubeCLT 工具链）|
| 板子 | 达妙 DM-MC02（喵板），STM32H723VGT6 |

---

## 三、编译 & 烧录

### 编译（命令行）

```bash
cd asdfghjk_backuo
cmake --preset Debug
cmake --build --preset Debug
# 产物：build/Debug/asdfghjk.elf
```

> 需要 `arm-none-eabi-gcc`、`cmake`、`ninja` 在 PATH 里（装 STM32CubeCLT 后都有）。

### 烧录

- **CLion**：右上角选 Debug 配置 → Run/Debug（OpenOCD + ST-Link 已配好）
- 或者命令行（示例）：

```bash
openocd -f stlink.cfg -c "program build/Debug/asdfghjk.elf verify reset exit"
```

### ⚠️ 用 CubeMX 重新生成代码时注意

- 手写代码都在 `USER CODE BEGIN/END` 里（`main.c`、`freertos.c`）——别写在块外面。
- **`Core/Inc/stm32h7xx_hal_conf.h` 里 `USE_HAL_UART_REGISTER_CALLBACKS` 改成了 `1U`**
  （USART1 / UART5 各自注册接收回调）——CubeMX 重新生成可能把它改回 `0U`，**要检查并改回 `1U`**，
  否则串口收不到（回调不再生效）。
- `BSP/`、`Devices/`、`App/` 不在 CubeMX 管理范围，重新生成不会动它们。
- CMake 源文件列表在用户维护的 `CMakeLists.txt` 的 `target_sources()` 里，新增 `.c` 记得加。

---

## 四、★ 可自定义的参数 / 宏定义位置

### 4.1 全局配置 —— `BSP/Inc/bsp_config.h`

| 宏 | 当前值 | 说明 |
|---|---|---|
| `CHANGE_HUANJING_MODE` | `1` | 1 = FreeRTOS（用 `osDelay`）；0 = 裸机（`HAL_Delay`）|
| `UART1_RX_SIZE` | `128` | USART1 接收缓冲大小（字节）|
| `UART1_TX_SIZE` | `64` | 发送缓冲 / 队列元素 data 大小（**必须 >= `usart_tx_t.data`**，也用于 `snprintf` 限长）|
| `UART1_TX_QUEUE_DEPTH` | `8` | 发送队列深度（条）|
| `CAN_FILTER_ID` | `0x000` | FDCAN 过滤器 ID（掩码为 0 时无意义）|
| `CAN_FILTER_MASK` | `0x000` | 掩码：`0x000` = 全收 |

### 4.2 应用层 —— `App/Src/app_tasks.c`

| 想改什么 | 位置 |
|---|---|
| **速度环 PID 参数**（`Kp/Ki/Kd/leijidemax/outputmax`）| `app_rtos_init()` 里 `speed_pid.*` |
| **电机 ID**（控制帧 ID / 反馈 ID）| `app_rtos_init()` 的 `motor_init(&motor1, &hfdcan1, 0x1FE, 0x205)` |
| **遥控器 → 目标转速映射**（用哪个通道、死区、最大 rpm）| `v_taskcan_rx()` 里 `rc_stick(rc.ch[3])` / `0.05f` / `300.0f` |
| **任务栈 / 优先级** | `app_rtos_init()` 的 `xTaskCreate(...)` |
| **电机反馈超时 / 遥控器超时** | 见 4.3 的 `motor_check_timeout` / `rc_check_timeout` |

### 4.3 设备驱动

| 想改什么 | 位置 |
|---|---|
| **Mahony 增益** `INS_KP`、角加速度低通 `INS_GYRO_ACC_LPF` | `Devices/Src/ins.c` 顶部 `#define` |
| **上电校准时长** `CALI_MS`（默认 2000ms）| `Devices/Src/ins.c` `ins_calibrate()` 内 |
| **遥控器超时判据**（默认 100ms）| `Devices/Src/rc.c` `rc_check_timeout()` |
| **电机反馈超时判据**（默认 100ms）| `Devices/Src/motor.c` `motor_check_timeout()` |

### 4.4 外设 / 板级

| 想改什么 | 位置 |
|---|---|
| **BMI088 量程 / ODR / 带宽**（`ACC_RANGE` / `ACC_CONF` / `GYRO_RANGE` / `GYRO_BANDWIDTH`）| `BSP/Src/bsp_imu.c` `bmi088_init()` |
| **CAN 过滤器配置** | `BSP/Src/bsp_can.c` `bsp_can_init()`（用 4.1 的宏）|
| **WS2812 帧长** `SPI6_TX_SIZE` | `BSP/Inc/bsp_dma.h` |
| **DMA 缓冲区**（`uart1_rx_buf` / `uart1_tx_buf` / `spi6_tx_buf`）| `BSP/Src/bsp_dma.c`（段 `.dma_buffers` → RAM_D1、`.dma_buffers_d3` → RAM_D3）|
| **USART 波特率/位数/校验** | CubeMX（`asdfghjk.ioc` → `Core/Src/usart.c`）|
| **FreeRTOS 堆大小 / 优先级** | `Core/Inc/FreeRTOSConfig.h` |
| **HAL 回调注册开关** | `Core/Inc/stm32h7xx_hal_conf.h`：`USE_HAL_UART_REGISTER_CALLBACKS 1U` |

---

## 五、已实现功能 & 使用方法

### 5.1 串口（USART1，115200 8N1）

- **接收**（中断，逐字节）：以 `!` 结束；`done=1` 后由任务读出，`shuzi = atoi(&receive[2])`。
  - 格式：`xx<数字>!`（前两个字节随便，例如发 `ab300!` → `shuzi=300`）
  - 调试中速度环的目标转速目前用这个 `shuzi`。
- **发送**：上层把字符串塞进队列，由 `v_usart1_tx_task` 用 DMA 发出：

```c
usart_tx_t msg;
msg.len = snprintf((char *)msg.data, UART1_TX_SIZE, "...\n");
xQueueSend(usart_tx_t_queue, &msg, 0);
```

- **当前的调试输出**（每 20ms 一次）：
  - `EUL:<roll>,<pitch>,<yaw>\n` —— 姿态角（FireWater 3 通道）
  - `m1.a=<角度>,s=<转速>,c=<电流>,t=<温度>\n` —— 1 号电机反馈（文本）
  - MOTOR 反馈在线时打 `m1...`；开机打一次 `rc ...`；IMU 初始化失败会打 `imu init err=... st=... acc=... gyro=...`

### 5.2 遥控器（DR16 / DBUS，UART5）

- UART5：**100000 8E1**（CubeMX 里是 9bit + even + 1 stop），18 字节/14ms
- 用法：

```c
rc.ch[0..3];   /* 原始 364~1684，中位 1024；rc_stick() 归一化到 -1~+1 */
rc.s1, rc.s2;  /* 拨杆：1=上 2=下 3=中 */
rc.online;     /* 100ms 没帧 → false */
```

- `rc_check_timeout(&rc)` 在 1ms 任务里周期调。
- 摇杆 → 目标转速：`SHUZI = rc_stick(rc.ch[3]) * 300`（**目前只是算出来，还没接到 PID**，见“未完成”）

### 5.3 CAN & 电机（GM6020）

- FDCAN1，经典帧，1Mbps。
- `bsp_can_init(&hfdcan1)` 在 `main()` 的 USER CODE 2 里调一次（过滤 + 启动 + 开中断）。
- 电机对象：

```c
static motor_t motor1;                                   /* 全局/静态 */
motor_init(&motor1, &hfdcan1, 0x1FE, 0x205);             /* 控制 0x1FE，反馈 0x205 */
/* 反馈：motor1.angle / speed / current / temp / online / last_rx_ms */
motor_check_timeout(&motor1);                            /* 1ms 任务里调 */
dji_send_current(&hfdcan1, 0x1FE, c1, c2, c3, c4);       /* 4 台电机一帧，±16384 ↔ ±3A(GM6020 电流模式) */
```

- 电机反馈 / 控制 ID 参考：GM6020 反馈 `0x205~0x20B`，当前模式 `0x1FE`（电压模式 `0x1FF`）；
  M3508/M2006 反馈 `0x201~0x208`，控制 `0x200/0x1FF`。
- 电机 100ms 无反馈 → `online=false` → 任务里 `cmd=0`（每 1ms 持续发 0 电流）。

### 5.4 IMU（BMI088，SPI2）

```c
bmi088_init();                                 /* 任务里调（内部用 osDelay）*/
_088_x_y_z_number_t g, a;
bmi088_read_anglespeed(&g);                    /* °/s */
bmi088_read_acceleration(&a);                  /* g   */
```

- 注意：**BMI088 加速度计 SPI 读要多一个 dummy 字节**（数据手册 6.1.2）—— `readxyz(..., dummy=1)` 已处理；
  陀螺仪不需要（`dummy=0`）。
- 初始化失败会打印 `imu init err=<err> st=<用在哪步> acc=<acc id> gyro=<gyro id>` 并停住该任务。

### 5.5 姿态解算（ins，Mahony）

```c
ins_init();          /* 清内部状态（四元数 = 单位） */
ins_calibrate();     /* 上电静止 2s：陀螺零偏 + 用重力初始化 roll/pitch —— 期间别动板子 */
ins_update();        /* 每 1ms 调一次（内部会读 BMI088 + 解算） */
ins_data()->roll / pitch / yaw;   /* 度 */
```

- 出处：**第一轮考核的 ins 稍微改了改**（数据源换成 BMI088，加了上电校准）。
- yaw 没有磁力计做绝对参考，会慢漂。

### 5.6 PID

```c
pid_t speed_pid;      /* 参数在 app_rtos_init() 里设 */
int16_t cmd = Calc_SpeedPID(&speed_pid, (float)target, (float)feedback, dt);
```

- 输出限幅 `outputmax`、积分限幅 `leijidemax`。
- `dt` 单位秒（这里 1ms 周期 → `0.001f`）；`Kd` 的量级要按 `dt` 调（1ms 时 Kd 很小）。

### 5.7 FreeRTOS 任务

| 任务 | 优先级 | 栈 | 周期 | 干什么 |
|---|---|---|---|---|
| `usart1_rx` | 2 | 128 | 3ms | 读 `done`，`atoi` → `shuzi` |
| `can_tx` | 3 | 1280 | 1ms | 速度环 + 发 0x1FE 电流帧 |
| `can_rx` | 4 | 280 | 1ms | 电机/遥控器超时检测、`SHUZI` 计算、打印 |
| `spi6` | 5 | 280 | 500ms | （WS2812，尚未实现）|
| `spi2` | 6 | 384 | 1ms | `ins_update()` + 打印欧拉角 |
| `usart1_tx` | 7 | 384 | 1ms | 队列取帧 → `writingdma()` DMA 发送 |

### 5.8 VOFA 数据

- 串口 115200，协议 **FireWater**
- 目前只有 `EUL:%.2f,%.2f,%.2f\n` 这一路采样数据（3 通道）
- ⚠️ 同一条串口还混着 `m1.a=...` 之类的文本行，VOFA 会把它们当数据解析 → 图上会出现尖峰；
  看波形前建议先清空 VOFA 缓冲，或把调试文本改到别的串口。

---

## 六、未完成 / 已知问题

- **6.5 综合应用**：PID 目标仍是串口 `shuzi`（没有切到遥控器 `SHUZI`）；拨杆使能开关未做；
  遥控器断联时 `SHUZI=0` 已算出但没进 PID；LED 状态指示（灯语）未做。
- **6.3 位置闭环**：未做（只有速度闭环）。
- **4.1 bsp_led / bsp_buzzer 封装 + 灯语**：未做（WS2812 任务为空、蜂鸣器只有裸 PWM 且已注释）。
- **4.2 串口“不写死在某个串口上”**：`bsp_uart` 里仍有 4 处 `huart1`（+ `app_tasks.c` 1 处）。
- **达妙 J4310**：未支持（目前只实现了 DJI 电机的反馈/控制帧）。
- 陀螺零偏只做了上电校准（未做温度补偿）。
- 测试记录尚未整理成文档（调试时的截图见沟通记录）。

---

## 七、参考与第三方

| 来源 | 用在哪 |
|---|---|
| [trobot](https://github.com/lym12321/trobot) | `bsp_can` 路由/回调设计、`bsp_imu` 初始化流程 |
| DJI RoboMaster GM6020 / M3508 / M2006 用户手册 | 电机反馈帧 / 控制帧格式 |
| DJI《DT7 & DR16 遥控器（接收机）用户手册》 | DBUS 帧结构（`rc.c` 的解码） |
| 本人第一轮考核的 ins（F103，MPU6050 版） | `Devices/Src/ins.c` 姿态解算（稍微改了改） |
| 本人第一轮考核的 UART 接收（F103 `HuanChongQu.c`） | `bsp_uart` 的 `'!'` 分帧接收 |
| [DM-MC02 例程](https://gitee.com/kit-miao/dm-mc02) | CubeMX 外设配置参考 |
| ST HAL / FreeRTOS | 官方库 |
