# CAN 发送状态跟踪接口说明

本目录集中跟踪 CAN 发送邮箱提交和完成状态，供底盘与执行模块共享。`TestCAN_Send(can, header, data, request)` 提交一帧并记录邮箱状态。`TestCAN_TxPoll()` 更新完成标记。`TestCAN_Abort(request)` 请求中止未完成发送。

| 参数 | 含义 |
| --- | --- |
| `can` | 已初始化的 CAN 句柄 |
| `header` | HAL CAN 帧头，包含标准/扩展 ID、帧类型和 DLC |
| `data` | 8 字节发送数据 |
| `request` | 调用者持有的发送状态，包含完成标志与待处理标记 |

邮箱满或发送完成异常时先检查调用频率、总线负载和邮箱完成回调。总线速率和过滤器在 CubeMX/CAN 初始化中调整。
