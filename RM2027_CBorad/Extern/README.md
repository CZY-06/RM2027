# C 板执行层

| 实现 | 调用者 | 职责 |
| --- | --- | --- |
| [Chassis_Wheels.c](Classic/Chassis_Wheels.c) | Classic 应用 | 将底盘请求转换为轮速和电流，处理反馈、输入仲裁和停车 |
| [Yaw_Axis.c](Gimbal/Yaw_Axis.c) | Gimbal 应用的底盘角色 | 处理 Yaw 轴现有的遥控测试、参数和状态反馈 |
| [Transport_Disc.c](Shoot/Transport_Disc.c) | Shoot 独立拨盘应用 | 处理 ET08 拨盘请求、M2006 转子速度反馈和电流给定 |
| [CAN_Tx.c](Common/CAN_Tx.c) | 各执行模块 | 跟踪 CAN 发送邮箱及完成状态 |

下板由 `Applacation/Board/LowerBoard.c` 统一启动 CAN2 并分发 FIFO0 给三个执行模块。联动模式仲裁见 [OperatingMode.c](../Applacation/Remote_Control/OperatingMode.c)，合并后的三模块联动仍待实车回归。底盘速度 PI 的接口和参数见 [底盘速度环接口速查表](Classic/底盘速度环接口速查表.md)。上板折叠轴尚未实车测试，观察实现与验证记录见 [Test/Gimbal_Test](../Test/Gimbal_Test/折叠轴验证记录.md)。公共遥控映射见 [Remote_Control_test](../RC_Control_Computation/Remote_Control_test.md)。
