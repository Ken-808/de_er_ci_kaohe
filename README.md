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
│   ├── Inc/app_params.h        # 7.5 串口参数管理（接口）
│   ├── Src/app_tasks.c         # 应用层：6 个 FreeRTOS 任务、控制环、调试打印
│   └── Src/app_params.c        # 7.5：串口命令解析 + EasyFlash ENV 读写 PID
├── BSP/                        # 板级驱动（和板子强相关、上层无关）
│   ├── Inc/
│   │   ├── bsp_config.h        # ★ 全局可调参数（见第四节）
│   │   ├── bsp_can.h           # FDCAN 收发 + 接收路由表
│   │   ├── bsp_uart.h          # 串口（队列发送 + 中断接收，'!' / 换行分帧）
│   │   ├── bsp_imu.h           # BMI088（SPI2）
│   │   ├── bsp_led.h           # WS2812（SPI6，GRB，9 字节）
│   │   ├── bsp_buzzer.h        # 蜂鸣器（TIM12 CH2 PWM）
│   │   ├── bsp_w25q64.h        # 外置 Flash W25Q64JV（OCTOSPI2）
│   │   ├── bsp_dma.h           # DMA 缓冲区（RAM_D1 / RAM_D3）
│   │   ├── bsp_uart_msg.h      # 发送队列元素类型
│   │   └── pid.h               # PID 算法组件
│   └── Src/                    # 对应 .c
├── Devices/                    # 设备驱动 / 功能组件
│   ├── Inc/{motor.h, rc.h, ins.h}
│   └── Src/{motor.c, rc.c, ins.c}
├── Middlewares/Third_Party/
│   ├── FreeRTOS/               # CubeMX 带的 FreeRTOS
│   └── EasyFlash/              # 官方 EasyFlash V4.1.99（MIT），已适配 W25Q64
│       ├── inc/{easyflash.h, ef_cfg.h, ef_def.h}
│       ├── src/{easyflash.c, ef_env.c, ef_utils.c}
│       └── port/ef_port.c      # 移植层：读/写/擦 → bsp_w25q64，互斥锁，默认 ENV
├── Core/                       # STM32CubeMX 生成（main.c / 外设初始化 / FreeRTOS 配置）
├── Drivers/                    # ST 的 HAL 库（含 OCTOSPI）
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

- 手写代码都在 `USER CODE BEGIN/END` 里（`main.c`、`freeRTOS.c`）——别写在块外面。
- ~~**串口回调注册开关**：`Core/Inc/stm32h7xx_hal_conf.h` 的 `USE_HAL_UART_REGISTER_CALLBACKS` 必须是 `1U`
  （USART1 / UART5 各自注册接收回调）。**CubeMX 重新生成会把它改回 0U**，需要在
  `Project Manager → Advanced Settings → Register Callbacks` 里勾上 `UART/USART`，或者生成后手动改回 `1U`。
  （`BSP/Src/bsp_uart.c` 里加了 `#error` 防呆，忘了改会编译报错提醒。）~~
- ~~**OCTOSPI2 的参数**（外置 W25Q64）：`Clock Presc = 8`、`Sample Shifting = Half Cycle`、
  `Device Size = 23`、`Clock Mode = High`、`Memory Type = Micron`、`Fifo Threshold = 1`；
  Mode = **Quad SPI**，并勾上 `Port1 CLK` / `Chip Select Port1 NCS` / `Data[3:0] = Port 1`（即 OCTOSPIM 路由）。
  引脚：PB2=CLK、PE11=NCS、PD11=IO0、PB0=IO1、PA3=IO2、PA1=IO3。~~
- `BSP/`、`Devices/`、`App/`、`Middlewares/Third_Party/EasyFlash/` 不在 CubeMX 管理范围，重新生成不会动它们。
- CMake 源文件列表在用户维护的 `CMakeLists.txt` 的 `target_sources()` 里，新增 `.c` 记得加。

---

## 四、★ 可自定义的参数（用户只需要打开两个文件）

> 日常调参只碰这两个文件：**`BSP/Inc/bsp_config.h`**（所有可调宏，含电机型号/ID）和
> **`App/Src/app_tasks.c`**（PID 参数、任务等）。

### 4.1 `BSP/Inc/bsp_config.h` —— 可调宏（全部在这里）

| 宏 | 当前值 | 说明 |
|---|---|---|
| `CHANGE_HUANJING_MODE` | `1` | 1 = FreeRTOS（用 `osDelay`）；0 = 裸机（`HAL_Delay`）|
| `UART1_RX_SIZE` | `128` | USART1 接收缓冲大小（字节）|
| `UART1_TX_SIZE` | `64` | 发送缓冲 / 队列元素 data 大小（**必须 >= `usart_tx_t.data`**，也用于 `snprintf` 限长）|
| `UART1_TX_QUEUE_DEPTH` | `8` | 发送队列深度（条）|
| `CAN_FILTER_ID` | `0x000` | FDCAN 过滤器 ID（掩码为 0 时无意义）|
| `CAN_FILTER_MASK` | `0x000` | 掩码：`0x000` = 全收 |
| `SWITCHMODE()` | PA15 上拉输入 | 板载用户按键（按下一般 = 0）；用来切换速度环 / 位置环，见 5.6 |
| `SPI6_TX_SIZE` | `9` | WS2812 一帧字节数（`spi6_tx_buf` 大小）|
| `LED_BRIGHTNESS` | `0.3f` | LED 亮度系数（0.0~1.0），`bsp_led_set()` 里乘在每个 RGB 通道上 |
| `BUZZER_BEEP_DUTY` | `500` | OK 回复的蜂鸣器提示音占空比（0~999，对应 TIM12 ARR）|
| `BUZZER_BEEP_MS` | `200` | OK 回复的蜂鸣器提示音时长（毫秒）|
| `RC_STICK_DEADZONE` | `0.05f` | 摇杆中位死区（`rc_stick()` 里处理）|
| `RC_STICK_MAX_RPM` | `300.0f` | 满杆对应的目标转速 rpm（`SHUZI = s * 该值`）|
| `RC_OFFLINE_MS` | `100` | 遥控器多少 ms 没帧判离线 |
| `MOTOR_OFFLINE_MS` | `100` | 电机反馈多少 ms 没帧判离线 |
| `MOTOR1_MODEL` / `MOTOR1_ID` | `MOTOR_MODEL_GM6020` / `7` | 1 号电机（CAN1）：型号 + ID（→ 控制帧/反馈帧/槽位由弱函数 `motor_resolve()` 算）|
| `MOTOR2_MODEL` / `MOTOR2_ID` | `MOTOR_MODEL_GM6020` / `1` | 2 号电机（CAN2）：型号 + ID |
| `INS_KP` | `0.8f` | Mahony 加速度计比例增益 |
| `INS_GYRO_ACC_LPF` | `0.3f` | 角加速度低通系数（0~1）|
| `INS_CALI_MS` | `2000` | 上电静止校准时长（毫秒）|

### 4.2 `App/Src/app_tasks.c` —— PID 默认值 / 电机 / 任务

| 想改什么 | 位置 |
|---|---|
| **速度环 / 角度环 PID 默认参数** | `app_rtos_init()` 里 `speed_pid.*` / `angle_pid.*`（motor1）、`speed_pid2.*` / `angle_pid2.*`（motor2，独立一份）|
| **电机 ID / 型号**（控制帧 / 反馈帧会跟着自动变）| 见 4.1 的 `MOTORx_MODEL` / `MOTORx_ID`（在 `bsp_config.h`）|
| **遥控器 → 目标转速映射**（用哪个通道）| `v_taskcan_rx()` 里 `rc_stick(rc.ch[3])` |
| **任务栈 / 优先级** | `app_rtos_init()` 的 `xTaskCreate(...)` |
| **速度环 / 位置环切换** | `v_taskcan_tx()` 的 `SWITCHMODE()` 判断 |

### 4.3 进阶（一般不常改，知道在哪就行）

| 想改什么 | 位置 |
|---|---|
| **BMI088 量程 / ODR / 带宽**（`ACC_RANGE` / `ACC_CONF` / `GYRO_RANGE` / `GYRO_BANDWIDTH`）| `BSP/Src/bsp_imu.c` `bmi088_init()` |
| **DMA 缓冲区**（`uart1_rx_buf` / `uart1_tx_buf` / `spi6_tx_buf`）| `BSP/Src/bsp_dma.c`（段 `.dma_buffers` → RAM_D1、`.dma_buffers_d3` → RAM_D3）|
| **EasyFlash 配置**（`EF_ERASE_MIN_SIZE` / `EF_WRITE_GRAN` / `EF_START_ADDR` / `ENV_AREA_SIZE`）| `Middlewares/Third_Party/EasyFlash/inc/ef_cfg.h` |
| **EasyFlash 默认参数**（`default_env_set`，**不能为空**）| `Middlewares/Third_Party/EasyFlash/port/ef_port.c` |
| **可管的 PID 参数表**（`param_table[]`）| `App/Src/app_params.c` |
| ~~**蜂鸣器 PWM 频率**（PSC / ARR）~~ | ~~CubeMX（TIM12）；`BSP/Inc/bsp_buzzer.h` 的 `BSP_BUZZER_MAX_DUTY` 对应 ARR~~ |
| ~~**USART 波特率/位数/校验**~~ | ~~CubeMX（`asdfghjk.ioc` → `Core/Src/usart.c`）~~ |
| ~~**OCTOSPI2 时钟分频 / 采样相位**~~ | ~~CubeMX（`asdfghjk.ioc`）或 `Core/Src/octospi.c`~~ |
| ~~**FreeRTOS 堆大小 / 优先级**~~ | ~~CubeMX（`FreeRTOS → Config parameters → TOTAL_HEAP_SIZE`）→ `FreeRTOSConfig.h`~~ |
| ~~**HAL 回调注册开关**~~ | ~~`Core/Inc/stm32h7xx_hal_conf.h`：`USE_HAL_UART_REGISTER_CALLBACKS 1U`~~ |

---

## 五、已实现功能 & 使用方法

### 5.1 串口（USART1，115200 8N1）

- **接收**（中断，逐字节）：缓冲区 `receive[48]`，以 **`!` 或换行 `\n`** 结束（`\r` 忽略，空行不算）。
- 收到一行后由 `usart1_rx` 任务调 `app_cmd_handle((char *)receive)` 处理（命令见 5.9）。
  - 不认识的命令直接忽略。（命令处理 `app_cmd_handle()` 是弱函数，换协议见 5.9）
- **发送**：上层把字符串塞进队列，由 `v_usart1_tx_task` 用 DMA 发出：

```c
usart_tx_t msg;
msg.len = snprintf((char *)msg.data, UART1_TX_SIZE, "...\n");
xQueueSend(usart_tx_t_queue, &msg, 0);
```

- **当前的调试输出**（每 20ms 一次）：
  - `EUL:<roll>,<pitch>,<yaw>\n` —— 姿态角（FireWater **3 通道**）
  - `M1:<角度>,<转速>,<电流>,<温度>\n` —— 1 号电机反馈（FireWater **4 通道**）
  - `M2:<角度>,<转速>,<电流>,<温度>\n` —— 2 号电机反馈（FireWater **4 通道**，motor2 在线时才有）
  - `rc <ch0>,<ch1>,<ch2>,<ch3> s1=<s1> s2=<s2> on=<0/1>\n` —— 遥控器一行（文本，20ms）
  - `targt=<目标速度>,spd=<实际速度>,cmd=<控制输出>,在线=<电机在线>,遥控=<遥控在线>,si=<s1>\n`
    —— **6.5 状态一行**（文本，2000ms 一帧；由 `v_taskcan_tx` 里 `app_status_send()` 发。
    含中文，串口助手编码选 GBK 或 UTF-8 与工程文件一致）
  - IMU 初始化失败会打 `imu init err=... st=... acc=... gyro=...`
- ⚠️ 同一条串口同时有 3 通道 / 4 通道 FireWater 帧和文本行，VOFA 的 FireWater 引擎会错位/乱码；
  调试建议用串口助手的文本模式，看波形时先只留一种帧。

### 5.2 遥控器（DR16 / DBUS，UART5）

- UART5：**100000 8E1**（CubeMX 里是 9bit + even + 1 stop），18 字节/14ms
- **接收用“空闲接收”对齐帧边界**（`HAL_UARTEx_ReceiveToIdle_IT` + `HAL_UART_RegisterRxEventCallback`）：
  帧间有 ~12ms 空闲，只有恰好收到 18 字节才当完整帧解析（起手不对齐的半个帧会被丢掉重收）
- 用法：

```c
rc.ch[0..3];   /* 原始 364~1684，中位 1024；rc_stick() 归一化到 -1~+1（含死区） */
rc.s1, rc.s2;  /* 拨杆：1=上 2=下 3=中 */
rc.online;     /* 100ms 没帧 → false */
```

- 摇杆 → 目标转速：`SHUZI = rc_stick(rc.ch[3]) * RC_STICK_MAX_RPM`（`rc.ch[3]` = 左摇杆竖直）
- **遥杆断联 → `SHUZI = 0`**（目标归零）
- **拨杆使能**：`s1` 拨到下（2）才使能电机；其他档位时 `v_taskcan_rx` 的 `SHUZI` 置 0，
  `v_taskcan_tx` 不进控制环并把 `SHUZI` / PID 积分清零（`cmd = 0`），防止一使能直接起飞。
  `s2` 目前只打印。

### 5.3 CAN & 电机（GM6020）

- **两路 CAN 都已启用**：FDCAN1（**PD0/PD1**，板载 CAN1 座）和 FDCAN2（**PB5/PB6**，板载 CAN2 座），
  经典帧，1Mbps；两路的 `FDCAN1_IT0 / FDCAN2_IT0` 中断都已打开。
  (`PA11/PA12` 是 USB，`PB13` 是 BMI088 的 SPI2_SCK——CubeMX 自动分配时别让 FDCAN 占上它们。)
- `main()` 的 USER CODE 2 里对两路都调了 `bsp_can_init(&hfdcan1)` / `bsp_can_init(&hfdcan2)`（过滤 + 启动 + 开中断）。
- 电机的 CAN 总线由 `motor_init(..., hfdcan, ...)` 的句柄决定：现在 motor1 在 CAN1（ID7 → 反馈 `0x20B`）、
  motor2 在 CAN2（ID1 → 反馈 `0x205`）；`bsp_can` 的路由表按 `(hfdcan, id)` 区分，两路互不干扰。
  再加一路 CAN 就是再加一个 `bsp_can_init(&hfdcanX)`。FDCAN3 未配（在 CubeMX 里开即可）。
- 电机对象：

```c
static motor_t motor1, motor2;                            /* 全局/静态 */
motor_init(&motor1, &hfdcan1, MOTOR1_ID, MOTOR1_MODEL);  /* CAN1 + ID7 → 控制 0x2FE 第 3 槽 / 反馈 0x20B */
motor_init(&motor2, &hfdcan2, MOTOR2_ID, MOTOR2_MODEL);  /* CAN2 + ID1 → 控制 0x1FE 第 1 槽 / 反馈 0x205 */
/* 反馈：motor1.angle / speed / current / temp / online / last_rx_ms */
/* motor1.ctrl_id / fb_id / id / model / slot 也都填好了 */
motor_check_timeout(&motor1);                            /* 1ms 任务里调 */
motor_send_current(&motor1, cmd);                        /* 按 motor1 自己的 ctrl_id / slot 发电流 */
motor_send_current(&motor2, cmd2);                       /* 2 号电机同理 */
```

- **换电机 ID 只改 `bsp_config.h` 的 `MOTORx_ID`**（换型号改 `MOTORx_MODEL`）。
  对应关系由弱函数 `motor_resolve(model, id, &ctrl_id, &fb_id, &slot)` 算：
  反馈 = `0x204 + ID`；控制帧 ID1~4 → `0x1FE`（槽 0~3）、ID5~7 → `0x2FE`（槽 0~2）。
  （当前配置：`MOTOR1_ID = 7`（CAN1）、`MOTOR2_ID = 1`（CAN2）。电机 ID 拨码要和这两个宏一致。）
- **换协议 / 型号**：在 `motor_model_t` 里加一项，然后**自己写一个同名 `motor_resolve()`（不加 `__weak`）**，
  它就会覆盖 `motor.c` 里的默认实现（默认实现见 `Devices/Src/motor.c`，是 `__weak` 的）。
- **反馈帧解析**也是弱函数：`motor_parse_feedback(model, data, len, &motor)`（默认 = DJI 格式：大端 角度/转速/电流/温度）。
  换型号就自己写同名函数（不加 `__weak`）覆盖它；时间戳/online 由 `motor_on_feedback()` 统一填。
- 发帧底层在 `dji_send_current()`（弱函数以外）；单电机发送用 `motor_send_current(&motor1, cmd)`。
- 电机反馈 / 控制 ID 参考：GM6020 反馈 `0x205~0x20B`，当前模式 `0x1FE`/`0x2FE`（电压模式 `0x1FF`/`0x2FF`）；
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
ins_update();        /* 1ms 周期调（内部读 BMI088 + 解算） */
ins_data()->roll / pitch / yaw;   /* 度 */
```

- 出处：**第一轮考核的 ins 稍微改了改**（数据源换成 BMI088，加了上电校准）。
- 任务用 `vTaskDelayUntil` 定 1ms 周期（≈1000Hz）。
- yaw 没有磁力计做绝对参考，会慢漂。

### 5.6 PID

```c
pid_t speed_pid;      /* 速度环，参数在 app_rtos_init() 里设，也可串口改（见 5.9） */
int16_t cmd = Calc_SpeedPID(&speed_pid, (float)target, (float)feedback, dt);

pid_t angle_pid;      /* 角度环（位置闭环）：误差=目标角-电机机械角，微分用电机转速 */
int16_t cmd = Calc_AnglePID(&angle_pid, target_deg, motor_angle_deg, motor_speed_dps, dt);
```

- 输出限幅 `outputmax`、积分限幅 `leijidemax`。
- `dt` 单位秒（这里 1ms 周期 → `0.001f`）；`Kd` 的量级要按 `dt` 调。
- 在 `v_taskcan_tx()` 里由板载按键 `SWITCHMODE()` 切换：
  - **按下** → 速度环：`Calc_SpeedPID(&speed_pid, SHUZI, motor1.speed, 1ms)`
  - **松开** → 位置环：目标角 `SHUZI`（度），反馈 `motor1.angle * 360/8192` 度，微分 `motor1.speed * 6`（°/s）
- **一台电机一套 PID**：motor1 用 `speed_pid/angle_pid`、motor2 用 `speed_pid2/angle_pid2`（`app_rtos_init()` 里照抄初值，各自独立积分）；
  两台**共用同一个目标 `SHUZI`**（左摇杆），模式切换也共用 `SWITCHMODE()`。
  串口参数管理（5.9）目前只注册了 motor1 那一套。

### 5.7 FreeRTOS 任务

| 任务 | 优先级 | 栈 | 周期 | 干什么 |
|---|---|---|---|---|
| `usart1_rx` | 2 | 128 | 3ms | `done` 后调 `app_cmd_handle()`（串口命令）|
| `can_tx` | 3 | 1280 | 1ms | 速度环 / 位置环（motor1、motor2 各一套 PID）+ 发电流帧 |
| `can_rx` | 4 | 280 | 1ms | 电机/遥控器超时检测、`SHUZI` 计算、`M1:`/`M2:`/`rc` 打印 |
| `spi6` | 5 | 280 | 500ms | LED（WS2812）—— 目前 `bsp_led_set` 被注释掉，先没点亮 |
| `spi2` | 6 | 384 | 1ms | `easyflash_init()` + `app_params_load()` + `ins_update()` + 打印欧拉角 |
| `usart1_tx` | 7 | 384 | 1ms | 队列取帧 → `writingdma()` DMA 发送 |

### 5.8 VOFA 数据

- 串口 115200，FireWater 帧：`EUL:`（3 通道）、`M1:`（4 通道）、`M2:`（4 通道）
- ⚠️ 两种帧通道数不同 + 还有文本行 → VOFA 解析会错位；建议清空缓冲后只看 `EUL`，或单独接文本调试

### 5.9 串口参数管理（7.5）

**命令**（USART1，`!` 或换行结尾）：

| 命令 | 作用 |
|---|---|
| `help` | 显示用法 |
| `list` | 列出 6 个参数（从 ENV 读）|
| `get <key>` | 读一个参数 |
| `set <key> <value>` | 改参数：**立即生效 + 写进 EasyFlash**（NG 模式下一次写）|
| `del <key>` | 删掉 ENV 里的 key（运行时值不变）|
| `default` | 清空 ENV 并写回默认（当前默认只有 `boot=1`）|

**可管 key**：`kp` `ki` `kd`（速度环）、`akp` `aki` `akd`（角度环）。

**完整演示**：

```
set kp 6.0        → OK kp=6.0         （速度环 Kp 立即变 6.0）
get kp            → kp=6.0
断电 → 上电        → 上电 app_params_load() 从 ENV 读回 → 还是 6.0
del kd            → OK del kd
default           → OK default
```

**提示音**：`app_params_reply()` 里判断回复以 `OK` 开头 → `bsp_buzzer_beep(BUZZER_BEEP_DUTY, BUZZER_BEEP_MS)`（占空比/时长在 `bsp_config.h`）。

**上电加载**：`v_taskspi2` 里 `easyflash_init()` 后调 `app_params_load()`，把 ENV 里存的值读进 `speed_pid/angle_pid`。

**换命令协议**：`app_cmd_handle()` 是弱函数，自己写一个同名函数（不加 `__weak`）就能整锅换掉命令集；
回复用公开的 `app_params_reply(fmt, ...)`（printf 风格，进发送队列，“OK”开头会响提示音）。
`bsp_uart` 只负责“收一行（`receive`/`done`）/ 发队列”，**不再带任何协议内容**（老的 `shuzi` 兜底已删）。

### 5.10 LED / 蜂鸣器（4.1）

```c
bsp_led_set(r, g, b);        /* WS2812（SPI6）：乘 LED_BRIGHTNESS 后编码 + DMA 发 9 字节 */
bsp_led_show();              /* 按当前 spi6_color 发 */
bsp_buzzer_set_duty(duty);   /* 蜂鸣器占空比 0~999（TIM12 CH2，≈4kHz）*/
bsp_buzzer_beep(duty, ms);   /* 响 ms 后自动关 */
```

- LED 驱动从旧工程 `245rmb` 的 `ws2812.c` **反汇编恢复**（GRB，0→100 / 1→110，9 字节）。
  亮度系数是 `bsp_config.h` 里的 **`LED_BRIGHTNESS`（0.0~1.0）**，`bsp_led_set()` 里乘到 R/G/B 上。
  `v_taskspi6` 里 `bsp_led_set(0xFF,0xFF,0xFF)` 目前被注释（还没验证点亮）。
- **灯语（状态语义）还没设计**，目前只有 `OK` 回复的蜂鸣器提示音。

### 5.11 外部 Flash & EasyFlash（7.3 / 7.4）

**W25Q64JV（8MB，OCTOSPI2 Port1）**：

```c
uint32_t bsp_w25q64_read_id(void);          /* 期望 0xEF4017 */
int bsp_w25q64_read(addr, buf, len);        /* 0x03 */
int bsp_w25q64_write(addr, data, len);      /* 0x02，按 256B 页拆，不擦 */
int bsp_w25q64_erase_sector(addr);          /* 0x20，4KB */
int bsp_w25q64_erase(addr, len);            /* 按扇区循环 */
```

- 全用**单线间接模式**（指令/地址/数据 1 线）。`OCTOSPI2` 配 `ClockPrescaler=8`（0x03 读命令 ≤ 50MHz）。
- 实测：JEDEC ID = `EF4017`；EasyFlash 开机计数 `boot=24 → 25`（断电保持）验证通过。

**EasyFlash**：

- 初始化：`easyflash_init()` —— **必须在任务里调**（调度器启动后；内部用 FreeRTOS 互斥锁，在 `main()` 里调会挂）。
- 现在的调用位置：`v_taskspi2` 开头。
- 读写接口：`ef_set_env(key, value)` / `ef_get_env(key)` / `ef_get_env_blob(...)` / `ef_del_env(key)`；
  NG 模式下 `set` 就写 Flash，`ef_save_env()` 是空操作（兼容旧版）。
- ENV 区：W25Q64 起始 `0x000000`，大小 `0x8000`（32KB，8 个扇区）。

---

## 六、未完成 / 已知问题

- **6.5 综合应用**：
  - **LED 灯语未设计**（LED 目前也没点亮：`bsp_led_set` 被注释，反汇编还原的驱动还没在硬件上验证）
- **6.3 位置闭环**：已实现（按键松开走角度环），已测试
- **6.4 姿态**：解算 + 1kHz 定时已有，**实测频率数据与转动验证记录没写**
- **4.1**：`bsp_led` / `bsp_buzzer` 封装有了；**亮度系数 `LED_BRIGHTNESS` 已有**；灯语没做
- **6.2 遥控器**：断联 → `SHUZI=0` 已接；`s1` 已用作使能开关；`s2` 未使用
- 达妙（DM）电机未支持（只有 DJI 电机）
- 陀螺零偏只做上电校准（无温度补偿）（不敢开，需要的话直接放散热口吹吹吧）
- `CubeMX` 重新生成后记得检查 `USE_HAL_UART_REGISTER_CALLBACKS=1U` 与 OCTOSPI2 的分频/采样参数

---

## 七、参考与第三方

| 来源 | 用在哪 |
|---|---|
| [trobot](https://github.com/lym12321/trobot) | `bsp_can` 路由/回调设计、`bsp_imu` 初始化流程 |
| DJI RoboMaster GM6020 / M3508 / M2006 用户手册 | 电机反馈帧 / 控制帧格式 |
| DJI《DT7 & DR16 遥控器（接收机）用户手册》 | DBUS 帧结构（`rc.c` 的解码） |
| 本人第一轮考核的 ins（F103，MPU6050 版） | `Devices/Src/ins.c` 姿态解算（稍微改了改） |
| 本人第一轮考核的 UART 接收（F103 `HuanChongQu.c`） | `bsp_uart` 的 `'!'` 分帧接收 |
| [EasyFlash](https://github.com/armink/EasyFlash)（MIT，V4.1.99） | 7.4 K-V 参数存储库（`Middlewares/Third_Party/EasyFlash`，官方源文件未改逻辑，只改了 `ef_cfg.h` 并重写 `port/ef_port.c`）|
| [damiao_mc02_bsp](https://github.com/yssickjgd/damiao_mc02_bsp) | W25Q64 的 OCTOSPI2 引脚/初始化参数参考 |
| 本人旧工程 `245rmb` 的 `ws2812.c` | `bsp_led`（由旧 ELF 反汇编恢复） |
| [DM-MC02 例程](https://gitee.com/kit-miao/dm-mc02) | CubeMX 外设配置参考 |
| ST HAL / FreeRTOS | 官方库 |

---

## 八、进阶教程：再加一台电机（含复制 PID）

> 目标：照着现有 motor1 / motor2 的写法，把第 3 台 GM6020 接进来（下面以“挂在 CAN1、ID = 2”为例）。
> 现状：motor1 = CAN1 + ID7（0x20B）、motor2 = CAN2 + ID1（0x205），每台一套独立 PID，共用目标 `SHUZI`。

### 步骤 1：硬件与 ID

- 接哪一路 CAN：**CAN1 = PD0/PD1**、**CAN2 = PB5/PB6**（CAN3 = PD12/PD13，见步骤 2）
- 电机 ID 拨码选一个**该总线上没被占用的 ID**（同一路 CAN 不能重号）
  - 反馈 ID = `0x204 + ID`；控制帧/槽位由 `motor_resolve()` 算（ID1~4 → 0x1FE 槽 0~3；ID5~7 → 0x2FE 槽 0~2）
- 24V 供电（走板载可控 XT30 的话要 PC13/PC14 拉高）、CAN_H/L 别接反、GND 共地、120Ω 终端

### 步骤 2：只在“要新开一路 CAN”时才做（例：FDCAN3）

CubeMX：

- FDCAN3 → Mode `Normal`、1Mbps、Classic；引脚 RX=**PD12** / TX=**PD13**（板载 CAN3 座）
- NVIC Settings 勾 **FDCAN3 IT0**
- 参数：**Message RAM Offset = 512**（FDCAN1=0、FDCAN2=256，三路别重叠）；Tx FIFO Queue = 8；Std Filters = 1；Rx FIFO0 = 16
- Generate 后确认 `main.c` 里有 `MX_FDCAN3_Init()`
- 在 `main.c` 的 USER CODE 2 加一句：

```c
  if (!bsp_can_init(&hfdcan3)) Error_Handler();
```

> 新电机挂在**已有**的 CAN1 / CAN2 上 → 这一步跳过。

### 步骤 3：`BSP/Inc/bsp_config.h` 加两个宏

```c
#define MOTOR3_MODEL            MOTOR_MODEL_GM6020
#define MOTOR3_ID               2       /* GM6020 的 ID（1~7）→ 反馈 0x206、控制 0x1FE 第 2 槽 */
```

### 步骤 4：`App/Src/app_tasks.c` 加电机对象

```c
static motor_t motor3;                  /* 挨着 motor1/motor2 写 */
```

`app_rtos_init()` 里加（跟 motor1/motor2 的 `motor_init` 放一起）：

```c
  if (!motor_init(&motor3, &hfdcan1, MOTOR3_ID, MOTOR3_MODEL)) { for (;;) { } }   /* 例：挂 CAN1 */
```

> ⚠️ `motor_init` 内部会注册 `(hfdcan, 0x204+ID)` 路由；**同一路 CAN 上同 ID 会注册失败返回 false → 进 `for(;;)` 卡住**（怀疑卡死先查 ID 是否重复）。

### 步骤 5：复制一份 PID（每台电机必须有**自己的** PID 对象）

1) 声明（挨着 `speed_pid2 / angle_pid2`）：

```c
static pid_t speed_pid3, angle_pid3;
```

2) 初始化：在 `app_rtos_init()` 里 **motor1 的 PID 初值设好之后**（`angle_pid.* = ...` 那段之后）加：

```c
  speed_pid3 = speed_pid;      /* 结构体赋值 = 各自独立的一份（含积分/误差状态） */
  angle_pid3 = angle_pid;
```

> 必须放在这里：此时 `speed_pid/angle_pid` 装的是代码默认值。
> 之后 `v_taskspi2` 里的 `app_params_load()` 只会用 ENV 覆盖 motor1 的 PID，不会动 motor3 的（想让它也受串口调参 → 见步骤 8）。

3) `v_taskcan_tx()` 里照 motor1/motor2 复制一份控制：

```c
      int16_t cmd3 = 0;
      ...
        if (motor3.online)
        {
          if (SWITCHMODE() == GPIO_PIN_RESET)
          {
            cmd3 = Calc_SpeedPID(&speed_pid3, (float)SHUZI, (float)motor3.speed, 0.001f);
          }
          else
          {
            float angle_deg3 = (float)motor3.angle * (360.0f / 8192.0f);
            cmd3 = Calc_AnglePID(&angle_pid3, (float)SHUZI, angle_deg3,
                                 (float)motor3.speed * 6.0f, 0.001f);
          }
        }
      ...
      else                                    /* 没使能 */
      {
        ...
        cmd3 = 0;
        speed_pid3.leiji = 0.0f;
        angle_pid3.leiji = 0.0f;
      }
      ...
      motor_send_current(&motor3, cmd3);      /* 发电流 */
```

### 步骤 6：反馈超时与 `M3:` 打印（`v_taskcan_rx`）

1) 加一个标志：`static volatile uint8_t m3_flag = 0;`
2) `v_taskcan_rx()` 的循环开头加超时检测：`motor_check_timeout(&motor3);`
3) 照 M2 那一段复制：

```c
      if (motor3.online)
      {
        usart_tx_t msg;
        if (m3_flag == 0)
        {
          msg.len = snprintf((char *)msg.data, UART1_TX_SIZE,
                             "M3:%hu,%hd,%hd,%hu\n",
                             motor3.angle, motor3.speed, motor3.current, motor3.temp);
          if (xQueueSend(usart_tx_t_queue, &msg, 0) == pdPASS) m3_flag = 1;
        }
      }
```

4) `v_usart1_tx_task()` 里每 20ms 复位标志的地方加 `m3_flag = 0;`

### 步骤 7：编译、烧录、验证

- 上电看串口有没有 `M3:<角度>,<转速>,<电流>,<温度>` → 有 = 上线了
- `s1` 拨到下（`si=2`）→ 推左摇杆 → 新电机跟着 `SHUZI` 转
- 没有 `M3:` 就按 5.3 的思路查：ID 拨码 vs `MOTOR3_ID`、总线对不对、供电/线/终端

### 步骤 8（可选）：让第 3 套 PID 也能被 7.5 串口参数管理

现在 `app_params.c` 的 `param_table[]` 只注册了 **motor1** 那一套（`app_params_init(&speed_pid, &angle_pid, ...)`）。要给 motor3 也加：

- `param_table[]` 里再加 6 个 key（如 `kp3/ki3/kd3/akp3/aki3/akd3`）
- 改 `app_params_init()` 的签名（多接一组 `pid_t *`）或在 `app_params_load()` 里单独 `ef_get_env_blob` 读出来
- `Middlewares/Third_Party/EasyFlash/port/ef_port.c` 的 `default_env_set` 里补上默认值
- 注意顺序：`app_params_load()` 在 `v_taskspi2` 里、调度器启动后跑；新 PID 的初值要在它之前赋值好

### ⚠️ 注意：同一控制帧一组的电机要“合帧发送”

DJI 电流帧一帧 4 槽：ID1~4 共用 `0x1FE`（槽 0~3）、ID5~7 共用 `0x2FE`（槽 0~2）。

`motor_send_current()` 每次只填**自己那一台**的槽，其它槽发 0。所以：

- **两台属于同一组（都在 ID1~4 或都在 ID5~7）且挂在同一路 CAN**：分别调用会把对方槽位清零 → 要自己用
  `dji_send_current(&hfdcan, ctrl_id, c0, c1, c2, c3)` 把几台拼进同一帧再发。
- 不同组（如 ID7 + ID2 都在 CAN1）或分别在不同 CAN 上：互不影响，照上面做即可。

（另：所有电机共用同一个目标 `SHUZI` 和 `SWITCHMODE()` 模式；要独立控制就得再分配遥控通道/上位机指令。）
