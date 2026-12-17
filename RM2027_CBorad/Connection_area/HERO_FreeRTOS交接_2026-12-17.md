# RM2027 步兵双 C 板 FreeRTOS 联调交接单

**交接人：HERO**　　**交接时间：2026-12-17 17:29:43（北京时间，UTC+8）**

## 1. 接手先核对版本

在 `RM2027_Foot_Soldier/RM2027_CBorad` 执行本文命令。当前工作区基线为 `98d12841234a4a40ddc72a549fb33f39f27cf158`，FreeRTOS 配置、生成源码与接入改动以这次交接的工作区或后续完整提交为准。拿到代码后，确认 `Core/Inc/FreeRTOSConfig.h`、`Core/Src/freertos.c`、`Core/Src/stm32f4xx_hal_timebase_tim.c` 和 `Middlewares/Third_Party/FreeRTOS/Source/` 齐全。

| 项目 | 当前结果 |
| --- | --- |
| PlatformIO | 主配置 10 个环境、独立测试配置 6 个环境、单 DAP 配置 6 个环境均已编译通过。 |
| STM32CubeIDE | C 板 Debug 已重新构建，0 错误、0 警告。 |
| 链接核对 | 在 `cboard_lower`、`cboard_upper`、`cboard_heading_debug`、`cboard_fold_angle_upper` 的 ELF 中核对了调度器、默认任务、SysTick 和 TIM6 中断入口。 |
| 上板验收 | 本轮待测。重点是两个时基、任务栈余量、UART1、遥控与双板通信在 RTOS 调度下的表现。 |

本机联调 BIN 的 SHA-256 如下。现场构建后请另外记录实际烧录文件的指纹。

```text
下板 cboard_heading_debug     63eaa5bdfbac24ad93a3d6b8079574b3b9c304a1e8b8662b9cc19bec34d351be
上板 cboard_fold_angle_upper  535622ba516fdee7e9b19d5ae5fd14b48a6db90f9ac9d528595cabd71a15b50b
```

## 2. HERO 版与此前交接的差异

| 项目 | 当前实现 |
| --- | --- |
| 编译与烧录 | 原有 `pio run -e ...` 命令继续使用。PlatformIO 应用环境与 CubeIDE 共用 CMSIS-RTOS2、Cortex-M4F 移植层及 `heap_4`。默认仍用双 DAP，单 DAP 是可选入口。单 DAP 的应用固件也参与这次编译验证，引导程序沿用独立入口。 |
| 执行顺序 | 外设和板级初始化仍在 `main()` 内。`osKernelStart()` 启动调度器后，`StartDefaultTask()` 按原顺序执行板级及联调轮询。任务创建失败或调度器返回时进入 `Error_Handler()`。 |
| 调度与内存 | `defaultTask` 栈为 4096 字节，FreeRTOS 堆为 16384 字节。任务进入后降到 `tskIDLE_PRIORITY`，与空闲任务共享优先级并持续轮询。UART1 仍逐字节收发，首轮实测重点核对串口错误和任务栈余量，暂按现有轮询结构验证。 |
| 时基与引脚 | HAL 用内部 TIM6 产生 1 ms tick，FreeRTOS 用 SysTick，配置为 1000 Hz。20 个物理引脚分配均与启用 RTOS 前相同。TIM10_CH1 仍在 PF6。 |
| 中断 | CAN1 RX0、CAN2 RX0、USART3、DMA1 Stream1 的抢占优先级由 0 改为 5。首轮记录串口溢出、遥控丢帧及 CAN 反馈超时。 |
| 折叠遥测接口 | HERO 版的 `TwoBoard_ReadFoldTelemetry()` 和 `LowerBoard_ReadFoldTelemetry()` 返回 `void`，团队版返回 `bool`。读取后分别判断 `StatusValid` 和 `DiagnosticValid`。串口上对应 `status_ok` 和 `diag_ok`，对应有效位为 1 时才用该组字段判定结果。 |
| 历史交接 | 14:01 版保留为历史记录。当前主机测试统一在 `Test/`，最新路径见下方。 |

相关实现见 [任务入口](../Core/Src/freertos.c)、[启动顺序](../Core/Src/main.c)、[FreeRTOS 配置](../Core/Inc/FreeRTOSConfig.h)、[引脚和中断配置](../RM2027_CBorad.ioc)及[板间接口](../TWO_Borad_Connect/Two_Board.h)。

## 3. 接手 Agent 的离线核对

```bash
git rev-parse HEAD
git status --short --branch
pio run -e cboard_lower
pio run -e cboard_upper
pio run -e cboard_imu_diag
pio run -e cboard_heading_debug
pio run -e cboard_fold_angle_upper
bash Test/Fold_Angle/run_host_tests.sh
bash Test/Heading/run_host_tests.sh
bash Test/Shoot_Test/run_host_tests.sh
python3 -m unittest discover -s Test/Flashing_Methods -p 'test_*.py'
sha256sum .pio/build/cboard_heading_debug/firmware.bin .pio/build/cboard_fold_angle_upper/firmware.bin
```

主机刷写测试含模拟操作。若提示缺少 `.pio` 下的单 DAP 镜像，按[单 DAP 接口说明](../Flashing_Methods/Single_DAP/README.md)先离线生成所需镜像，再重跑测试。

## 4. 上板测试顺序

### 4.1 选板和烧录

现场人员先确认目标板和固件布局。首轮关闭遥控、断开执行机构动力并支撑云台，控制板单独供电。默认双 DAP 逐板烧录，直接上传时只连接目标板的探针。若板上已有需保留的分区引导，先按[烧录方式](../Flashing_Methods/README.md)核对入口与布局。

```bash
# 下板单板只读诊断
pio run -e cboard_imu_diag -t upload
# 切换到双板联调时分别烧录
pio run -e cboard_heading_debug -t upload
pio run -c Test/Gimbal_Test/angle_platformio.ini -e cboard_fold_angle_upper -t upload
```

### 4.2 分阶段验收

| 步骤 | 操作 | 通过条件与留档 |
| --- | --- | --- |
| ① 调度与双时基 | 单板刷 `cboard_imu_diag`。用对应 ELF 调试，在 `StartDefaultTask()` 和 `ImuDiagnostic_Poll()` 验证任务已运行。继续运行一段已知时间后再暂停，比较 HAL 和 RTOS 的 tick 增量。 | 任务反复进入轮询，`uwTick` 和 RTOS tick 均持续增长，增量与经过时间相符。记录是否进入 `Error_Handler`、`HardFault_Handler` 或断言。现场若有临时栈监测，记录 `uxTaskGetStackHighWaterMark()` 的最小值和单位。 |
| ② IMU 与串口 | 继续用只读环境静置完成标定，保存约 60 秒 UART1 日志，再按已知方向缓慢转动板。 | 记录 `valid`、`cal`、`rate_hz`、`dt_us`、`jitter_us`、`gaps`、`yawRate` 和静止漂移。方向和采样表现与此前现场基线对照。 |
| ③ 双板无动力通信 | 换一对联调环境，对照 CAN1 心跳、USART3 遥控输入与 UART1 诊断。现场允许时，在动力仍断开的条件下用已知输入检查 UART1 接收和遥控模式切换。 | 保存 `ET08/LOWER/HEAD/FOLD` 原始行，记录模式变化是否对应输入，以及是否新增 UART 溢出、遥控掉线或 CAN 超时。单独记录 `status_ok`、`diag_ok`。 |
| ④ 带载低速与恢复 | 前三步通过后，由现场人员恢复动力。按此前联调流程逐项复测低速转向、松杆制动、云台端点和保持，再分别测急停、遥控失联与通信恢复。 | 记录操作时刻、控制指令、反馈及实际表现。出现意外运动、持续振荡或失能时停止本项，保留异常前后日志和视频。 |

串口使用实际枚举的设备。使用网页调参时，先释放串口监视器占用的同一端口。

```bash
ls -l /dev/serial/by-id/
pio device monitor -p <实际串口> -b 115200 --filter time --filter send_on_enter
```

## 5. 回传给 HERO

| 现场时间 | 板卡、环境、提交及 BIN 指纹 | 测试项与工况 | 预期及实测 | 结果 | 日志或视频 |
| --- | --- | --- | --- | --- | --- |
|  |  | 调度、双时基和栈余量 |  | 待测 |  |
|  |  | IMU 标定、采样率及轴向 |  | 待测 |  |
|  |  | UART1、遥控和双板通信 |  | 待测 |  |
|  |  | 带载低速、端点保持与保护恢复 |  | 待测 |  |

Agent 保存构建输出、检查版本并整理异常前后的原始数据。现场人员确认实际动作和机构状态。结果用通过、异常或未测填写。新增公开接口前先查本地的声明、实现和调用点，再与 HERO 确认。

**署名：HERO**
