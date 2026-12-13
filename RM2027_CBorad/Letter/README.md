# Letter 串口状态输出

本目录由原 `Applacation/Diagnostics` 移到工程根目录并重命名而来，保存下板 UART1 的文本状态输出。

| 实现 | 职责 | 调用接口 |
| --- | --- | --- |
| [Classic_Diagnostics.c](Classic_Diagnostics.c) | 每 500 ms 采样底盘、控制来源和 Yaw 状态，通过主循环逐字节发到 UART1 | `ClassicDiagnostics_Poll()`，由 `ClassicApp_Report()` 调用 |
| [Yaw_Diagnostics.c](Yaw_Diagnostics.c) | 将 Yaw 的模式、位置、反馈和发送计数格式化到调用者的缓冲区 | `Gimbal_YawFormat(line, size)`，返回格式化长度 |

当前下板文本输出共用 Classic 的发送缓冲区。Yaw 格式化函数只填写缓冲区，避免两个模块同时向 UART1 写入导致行内容交错。`CLASSIC_VOFA_ENABLED` 选择 JustFloat 时，使用已有波形输出入口。

控制命令的接收与解释在 [Remote_Control](../Applacation/Remote_Control/远程控制接口速查表.md)。CAN2 发送完成跟踪在 [CAN_Tx.h](../Extern/Common/CAN_Tx.h)。模块导航见 [工程首页](../README.md)。
