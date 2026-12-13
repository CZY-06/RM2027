# 双 C 板应用入口

| 目录 | 内容 | 文档入口 |
| --- | --- | --- |
| `Board/` | 上下板应用调度 | [板卡调度接口速查表](Board/板卡调度接口速查表.md) |
| `Remote_Control/` | 遥控、键鼠、控制源与模块权限 | [远程控制接口速查表](Remote_Control/远程控制接口速查表.md) |
| `Classic/` | 四轮底盘应用 | [Classic 接口速查表](Classic/Classic接口速查表.md) |
| `Gimbal/` | 云台应用 | [Gimbal 接口速查表](Gimbal/Gimbal接口速查表.md) |
| `Shoot/` | 拨盘应用 | [Shoot 接口速查表](Shoot/Shoot接口速查表.md) |

UART1 的文本状态输出位于工程根目录的 [Letter](../Letter/README.md)。

| PlatformIO 环境 | 板卡 | 上电后运行的应用 |
| --- | --- | --- |
| `cboard_lower`（默认） | 下 C 板 | Classic 四轮、Gimbal 的 Yaw、Shoot 的乒乓球运输拨盘。三个模块共用 CAN2 和一次 UART1 输入读取。 |
| `cboard_upper` | 上 C 板 | CAN1 意图接收及 UART1 状态报告。折叠轴观察须显式使用[测试配置](../Test/Gimbal_Test/折叠电机角度检查.md)，待实车验证。 |

下板开机进入联动模式。A 上位选遥控，下位选键鼠；B 上位请求小陀螺和摩擦轮；C 中/上位为 1/4 球意图；D 下/上位请求折叠/升起。新动作等待行程与速度标定。完整权限和执行进度见 [远程控制接口速查表](Remote_Control/远程控制接口速查表.md)。

## 下板单测

通过 UART1（115200、8-N-1）发送单个大写字符即可切换，不需要重新烧录。切换后摇杆回中。文本诊断显示 `LOWER mode=...`。串口 `!` 急停，`x` 解除急停。

| 字符 | 模式 | 实物范围 |
| --- | --- | --- |
| `A` | ALL | 恢复三模块联动 |
| `C` | CHASSIS | 四个 M3508，ID 1～4；右杆用于底盘自转 |
| `G` | YAW | J4310，ID 6；右杆或鼠标横向控制 |
| `D` | DISC | M2006，ID 5；定量吐球请求，执行待单球行程标定 |

默认上传使用 `pio run -t upload`，明确选择上板使用 `pio run -e cboard_upper -t upload`。CubeIDE 使用 [Board_Config.h](../Core/Inc/Board_Config.h) 的板卡角色。

- [Classic 接口速查表](Classic/Classic接口速查表.md)
- [Gimbal 接口速查表](Gimbal/Gimbal接口速查表.md)
- [Shoot 接口速查表](Shoot/Shoot接口速查表.md)
- [执行层说明](../Extern/README.md)
- [遥控接口速查表](../RC_Control_Computation/Remote_Control_test.md)

双板 CAN1 周期意图、心跳和超时接口见 [TWO_Borad_Connect](../TWO_Borad_Connect/TWO_Borad_Connect接口速查表.md)。上板电机待测配置见 [上板电机接口速查表](../Test/Upper_Board/上板电机接口速查表.md)。
