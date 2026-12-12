# C 板遥控器接收与调用指南

适用于大疆 DT7 + DR16 和天地飞 ET08 + RF206S。新人第一次接手时，可以先完成一个小目标：推动左摇杆，在调试器里看到 `LeftX` 变化；关闭发射机，看到 `Online` 变为 `false`。接收模块发布输入状态，当前 Classic_test 已将摇杆接入四轮控制。只验证遥控器时可让 C 板供电、电调断电；验证运动时先架空四轮。

## 1. 接线和协议选择

接收机接在 C 板 PWM/DBUS 共用连接器的第 8 列。**C8 接信号，B8 接 5V，A8 接 GND**。板载电路将反相信号送到 `PC11 / USART3_RX`。每次接一只接收机；无线 DAP 键盘使用另一路 USART1。

| 发射机与接收机 | 接收机输出 | 代码选择 | 串口线上的格式 | 一帧长度 |
|---|---|---|---|---|
| DT7 + DR16 | DBUS | `RC_DT7` | 100000 bit/s，8E1 | 18 字节 |
| ET08 + RF206S | 标准 SBUS | `RC_ET08` | 100000 bit/s，8E2 | 25 字节 |

切换设备时，在 [main.c](../Core/Src/main.c) 中搜索 `remote.Protocol`，修改为表中的枚举值，再编译、烧录。当前 C 板测试固件选择 ET08；RC_StructInit 的库默认值仍为 DT7。驱动会设置相应的停止位。F407 的 HAL 使用 `UART_WORDLENGTH_9B` 加偶校验，实际有效载荷是 8 个数据位。

移植到新工程时核对 USART3 RX 的 DMA 配置：DMA1 Stream1 / Channel4，Normal 模式，外设到内存，双方字宽为 Byte，内存地址递增。启用 USART3 和 DMA1 Stream1 中断。工程内的配置可直接对照 [usart.c](../Core/Src/usart.c)、[dma.c](../Core/Src/dma.c) 和 [stm32f4xx_it.c](../Core/Src/stm32f4xx_it.c)。

## 2. 应用层怎么调用

四个常用接口集中在 [RC_Control.h](RC_Control.h)。

| 接口 | 调用时机 | 返回值或作用 |
|---|---|---|
| `RC_StructInit(&RC_InitStructure)` | 填配置前 | 默认 DT7、120 ms 超时，UART 句柄由调用者填写。 |
| `RC_Init(&RC_InitStructure)` | DMA 和 USART3 初始化完成之后 | `HAL_OK` 表示 DMA 已启动。初始化成功后重复调用会返回 `HAL_ERROR`。 |
| `RC_Poll()` | 主循环持续调用 | 检查超时，清空过期输入；UART/DMA 就绪时重启异常接收。 |
| `RC_Read(&rc)` | 应用要读取输入时 | 一次复制完整快照。`true` 表示输入可用；完成初始化后即使离线也可以读取诊断计数。 |

当前 C 板应用在 `main.c` 中显式设置 `remote.TimeoutMs = 200U`，单位为 ms。失控标志或 UART 错误触发时，接收模块立即撤销在线状态；收到丢帧标志的帧只累计 `LostFrames`，并等待后续有效帧。连续 200 ms 没有有效帧才按超时离线，因此本设置会把这种情况下的停车等待时间延长到 200 ms。

**初始化示例**。当前工程已经在 `USER CODE BEGIN 2` 中做了这一步，移植时才需要添加。使用 `huart3` 的源文件包含 `usart.h` 和 `RC_Control.h`。

```c
RC_InitTypeDef RC_InitStructure;
RC_StructInit(&RC_InitStructure);
RC_InitStructure.UART = &huart3;
RC_InitStructure.Protocol = RC_DT7;           /* 天地飞选 RC_ET08。 */
if (RC_Init(&RC_InitStructure) != HAL_OK)
{
  Error_Handler();
}
```

**读取示例**。下例可以放在应用层，用同一函数读取两种遥控器的左摇杆。主循环仍持续调用 `RC_Poll()`。离线时将输出置零，调用者也应撤销上一条持续性控制指令。

```c
#include "RC_Control.h"

/* x 和 y 由调用者提供，返回值表示这次输入是否可用。 */
bool App_ReadLeftStick(int16_t *x, int16_t *y)
{
  RC_StateTypeDef rc;
  if (x == NULL || y == NULL) return false;
  *x = 0;
  *y = 0;
  if (!RC_Read(&rc)) return false;

  if (rc.Protocol == RC_DT7)
  {
    *x = rc.Input.DT7.LeftX;
    *y = rc.Input.DT7.LeftY;
  }
  else
  {
    *x = rc.Input.ET08.LeftX;
    *y = rc.Input.ET08.LeftY;
  }
  return true;
}
```

`Input` 是联合体，读取与 `rc.Protocol` 对应的成员。摇杆字段保留接收机方向，以 1024 为中心做了减法。将其换算成底盘 m/s 前，先记录实车中位、两端值和正方向。连续两次 `RC_Read()` 可能返回同一帧；需要判断是否收到了新样本时，可比较 `GoodFrames`。

## 3. 去哪里找控件

| 控件 | DT7 / DR16 | ET08 / RF206S |
|---|---|---|
| 摇杆 | `RightX/RightY/LeftX/LeftY`；驱动接受中心化值 −660 至 +660 | 同名字段。CH1/2 为右 X/Y；**CH3 为左 Y，CH4 为左 X**。 |
| 拨杆 | `SwitchLeft/SwitchRight`；1 上、3 中、2 下 | CH5 → `SaSb`，CH6 → `SdSc`。六档索引 0～5；`ET08_SWITCH_UNKNOWN`（0xFF）表示未匹配。 |
| 旋钮或拨轮 | `Dial` | CH7/8 → `KnobLeft/KnobRight`。 |
| 其他输入 | `MouseX/Y/Z`、`MouseLeft/Right` 和键盘位图 `Keys` | `Raw[0..15]` 对应 CH1～CH16，`Digital17/18` 是两个数字通道。 |

天地飞的六档中心沿用旧队 RF206S 的测量值，索引 0～5 依次对应 **1896、1694、1493、554、353、151**。若摇杆正常、拨杆常显示 0xFF，先查看 `Raw[4]` 或 `Raw[5]` 的六个实测值，确认发射机的通道混控和端点配置。[DT7 字段](DT7.h) · [ET08 字段](ET08.h) · [六档匹配实现](ET08.c)

## 4. 收帧和掉线怎么判断

数据经过 **USART3 → DMA → 空闲事件 → 协议解码 → 状态快照**。接收层按当前协议的帧长切分一次 DMA 事件中的完整帧；批次长度不整除帧长时，丢弃整个批次并等待下一次边界。两种解码函数也可以直接用录制的字节测试：`DT7_Decode(data, size, &dt7)`、`ET08_Decode(data, size, &et08)`。ET08 解码返回 true 表示格式有效，还应检查帧内的失控和丢帧标志。[公共接收实现](RC_Control.c) · [DBUS 解码](DT7.c) · [SBUS 解码](ET08.c)

| 调试现象 | 应查看的值 | 含义和下一步 |
|---|---|---|
| 摇杆不动，但接收正常 | `GoodFrames`、`LastGoodTick` 持续更新 | 静止时仍会收帧。依次推动单个摇杆，确认通道映射。 |
| 一直不上线 | `GoodFrames == 0` | 检查供电、绑定、C8 信号线、协议选择，以及 RF206S 是否输出标准 SBUS。 |
| 有串口活动，没有有效输入 | `BadFrames` 或 `UartErrors` 增长 | 前者是长度或内容无效；后者是 UART 错误。检查停止位、接线和 DMA 配置。 |
| ET08 偶发丢帧 | `LostFrames` 增长 | 保留上一有效快照，该帧不刷新有效时间。按 `TimeoutMs` 判断离线，当前 C 板应用设为 200 ms。 |
| ET08 报告失控 | 顶层 `rc.Failsafe == true` | 立即离线并清空 `Input`。失控原因从顶层读取，下一有效帧恢复在线。 |

**实车交接建议**：开启发射机并记录四轴中位、端点和每档拨杆值；然后保持接收机供电，关闭发射机，记录 `Online`、`Failsafe` 和 `GoodFrames` 的变化；最后重新开机确认可恢复。若 RF206S 断控后持续发送固定通道值且没有 failsafe 标志，串口仍会收到好帧，需要核对接收机的失控输出设置。当前交接已有模拟帧和编译验证，实物结果待记录。

## 5. 扩展模块时注意

`HAL_UARTEx_RxEventCallback()` 和 `HAL_UART_ErrorCallback()` 在工程中各有一个实现。新增 DMA 串口时，在同一回调入口按 UART 句柄分发。在应用层使用 `RC_Read()` 获取快照，调试时可观察 `RC_Control.c` 内部的 `latest`。底盘速度、控制权选择和拨杆模式映射属于上层应用，修改这些策略时可继续复用本目录的协议解码。

## 6. C 板底盘联调：摇杆、键盘和控制权

当前固件通过 CAN2 对四台 C620 发送底盘组帧，CAN1 留给双 C 板之间通信。USART3 读取遥控器；打开 [键盘页面](../Test/Classic_test/keyboard.html) 后，USART1 接收电脑端的键。当前固件选用 ET08；改用 DT7 时在 main.c 选择 RC_DT7 并编译烧录。无需改 CubeMX 外设参数。

USART1 当前默认输出 JustFloat 波形，可用 VOFA+ 观察，同时用 ET08 操作底盘。查看网页文本回传时，将 `classic_test.h` 中的 `CLASSIC_VOFA_ENABLED` 改为 0 后编译烧录。配置与通道表见 [VOFA+ 调参指南](../PID/VOFA+波形观察与PID调参指南.md)。

- 左杆 Y 控制前后，左杆 X 控制左右平移，SB 中档或下档时右杆 X 控制底盘旋转，SB 上档时用于增减 Yaw 目标角度，切换后右杆回中接管。Yaw 使用位置速度模式，限速与满杆目标角度变化率均为 0.30 rad/s，回中保持目标角度，说明见 `Test/Gimbal_Test/Yaw遥控测试说明.md`。输入死区 ±60，以 ±660 为满行程；合成平移限幅 1.00 m/s，旋转限幅 3.00 rad/s。ET08 在 `RemoteVelocity()` 中分别采用中心化 `LeftY`、`LeftX`、`RightX` 的正号映射，按实车反馈修正方向。左右平移与旋转已确认方向正确，前后轴本次改为正号映射，需重新烧录确认。
- 上电先让三个参与控制的轴回中。键盘的 W/S/A/D/Q/E 可在摇杆运动期间直接接管。松开运动键先发零电流；停止流程结束并检测到摇杆回中后，下一次拨杆才会重新产生运动。键盘连接后的空闲心跳不会一直抢占摇杆。
- 遥控驾驶过程中正常经过中位时保留控制资格。三帧零电流停车流程结束后，继续响应新的摇杆方向；这可避免快速跨过中位时必须再次回中才能驾驶的问题。键盘接管、明确急停、离线或控制故障后仍需重新回中取得资格。
- 按住空格抑制两路运动。释放空格后摇杆仍需回中。如果空格按住期间无线链路中断，键控停止保持到恢复连接并收到页面的释放字节。运动键通信中断时，150 ms 超时停车；当前遥控超时为 200 ms；四轮中任一反馈超过 50 ms 时撤销运动。
- 调试器观察 classic_status.Source（0 空闲、1 遥控、2 键盘、3 单轮测试）、RemoteOnline、RemoteArmed、ForwardMps、LeftMps、YawRadps 和 OnlineMask。四轮在线时 OnlineMask 的低四位应全为 1。不要用断点暂停正在运动的固件。
