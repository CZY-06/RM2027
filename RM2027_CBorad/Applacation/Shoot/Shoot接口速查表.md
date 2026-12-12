# Shoot 接口速查表

当前模块用于乒乓球运输拨盘。下板固件 `cboard_lower` 使用底盘 C 板 CAN2 上的 M2006 + C610，电调 ID 5。

| 函数 | 参数及返回值 | 调用时机 |
| --- | --- | --- |
| `ShootApp_Init(can)` | 传入已完成外设初始化的 CAN2 句柄，返回 HAL 状态 | 在本固件初始化 ET08 接收后调用一次 |
| `ShootApp_Poll()` | 无参数 | 主循环在 `RC_Poll()` 后调用，更新输入、反馈和速度给定 |

SC 中位时左杆先回中，再前推运行。回中、退出中位、遥控离线或反馈超时时撤掉驱动电流。转子试转目标为 190 rpm，电流限幅为 0.8 A。参数与执行代码见 [Transport_Disc.c](../../Extern/Shoot/Transport_Disc.c)。
