# Gimbal 接口速查表

两份板卡固件按 `RM2027_BOARD_ROLE` 选择本板的执行模块。

| 函数 | 参数及返回值 | 调用时机 |
| --- | --- | --- |
| `GimbalApp_Init(can, uart)` | CAN2 与 UART1 句柄，返回所选执行模块的 HAL 状态 | 在底盘板上由 LowerBoard 启动 CAN2。上板正式入口预留；折叠测试配置使用 CAN2 和 UART1 报告 |
| `GimbalApp_Poll(keyboardOverride)` | 下板传入键盘接管或模式禁止标志，上板传入 `false` | 主循环每轮调用，由本板角色处理 Yaw 或折叠轴观察 |

Yaw 的状态类型与接口见 [Yaw_Axis.h](../../Extern/Gimbal/Yaw_Axis.h)，尚未实车验证的折叠轴观察接口见 [Gimbal_Observe.h](../../Test/Gimbal/Gimbal_Observe.h)。已有现场记录与操作说明见 [Yaw 遥控测试说明](../../Test/Gimbal/云台测试入口与接口调试指南.md)。

Yaw 电机地址、MIT 量程、位置变化率和控制增益在 `Extern/Gimbal/Yaw_Axis.c` 配置，改动前先核对驱动器回读量程和机械方向。折叠/俯仰的测试目标与软限位在 `Test/Gimbal/` 的独立配置中，未验证限位前保持小范围目标。
