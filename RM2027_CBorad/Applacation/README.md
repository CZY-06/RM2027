# 双 C 板应用入口

| PlatformIO 环境 | 板卡 | 上电后运行的应用 |
| --- | --- | --- |
| `cboard_lower`（默认） | 下 C 板 | Classic 四轮、Gimbal 的 Yaw、Shoot 的乒乓球运输拨盘。三个模块共用 CAN2 和一次 UART1 输入读取。 |
| `cboard_upper` | 上 C 板 | 上板基础入口；折叠轴观察与 UART1 报告须显式使用[测试配置](../Test/Gimbal_Test/折叠电机角度检查.md)，待实车验证。 |

下板开机进入联动模式。A 拨杆选择遥控、键盘或禁控；B 中位分配右杆给 Yaw，C 中位分配左杆给运输拨盘，C 上位请求底盘自转。当前六态输入对 A/D 中位的限制与待实现机构见 [远程控制接口速查表](远程控制接口速查表.md)。

## 下板单测

通过 UART1（115200、8-N-1）发送单个大写字符即可切换，不需要重新烧录。切换后摇杆回中。文本诊断显示 `LOWER mode=...`。串口 `!` 急停，`x` 解除急停。

| 字符 | 模式 | 实物范围 |
| --- | --- | --- |
| `A` | ALL | 恢复三模块联动 |
| `C` | CHASSIS | 四个 M3508，ID 1～4；右杆用于底盘自转 |
| `G` | YAW | J4310，ID 6；SB 中位、右杆回中后控制 |
| `D` | DISC | M2006，ID 5；SC 中位、左杆回中后前推运行 |

默认上传使用 `pio run -t upload`，明确选择上板使用 `pio run -e cboard_upper -t upload`。CubeIDE 使用 [Board_Config.h](../Core/Inc/Board_Config.h) 的板卡角色。

- [Classic 接口速查表](Classic/Classic接口速查表.md)
- [Gimbal 接口速查表](Gimbal/Gimbal接口速查表.md)
- [Shoot 接口速查表](Shoot/Shoot接口速查表.md)
- [执行层说明](../Extern/README.md)
- [遥控接口速查表](../RC_Control_Computation/Remote_Control_test.md)
