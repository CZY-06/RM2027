# Remote_Control_test 接口速查表

公共遥控入口位于 `RC_Control_Computation/Remote_Control_test.c` 和同名头文件。底层 USART DMA 与帧解码仍由 `RC_Control_Computation` 提供。

| 接口 | 参数及返回 | 调用时机 |
| --- | --- | --- |
| `RemoteControlTest_Init(&huart3, RC_ET08)` | USART3 和协议，返回 HAL 状态 | 外设和 DMA 初始化后调用一次 |
| `RemoteControlTest_Poll()` | 无参数 | 主循环中先更新接收超时和异常恢复 |
| `RemoteControlTest_Read(&input)` | 成功返回 true，并提供同一时刻的原始快照和归一化轴值 | 执行模块需要输入时调用 |

`Forward`、`Left`、`Turn` 均为有符号比例，死区为 ±60，满行程为 ±660。ET08 沿用本车左杆前推为正的约定。SB、SC 解码为上 0、中 1、下 2。离线时三个轴归零、档位为 0xFF；DT7 保留原有轴方向映射，SB 和 SC 返回 0xFF。底盘测试的右杆只控制底盘自转。

下板固件 `cboard_lower` 共用这一输入接口。联动与单测的轴分配、UART1 切换字符见 [双板应用入口](../Applacation/README.md)。上板 `cboard_upper` 的折叠轴观察须通过[云台测试配置](../Test/Gimbal_Test/折叠电机角度检查.md)启用。

接收快照包含 SA、SB、SC、SD，控制来源和功能矩阵见 [远程控制接口速查表](../Applacation/Remote_Control/远程控制接口速查表.md)。
