# ZDT_X42S V2.0 X 固件接口速查表

| 函数 | 参数意义 | 用途 |
| --- | --- | --- |
| `ZDT_X_StructInit(&ZDT_X_InitStructure)` | `ZDT_X_InitStructure`：`ZDT_X_InitTypeDef` 初始化结构体 | 填默认 CAN 和地址 |
| `ZDT_X_Init(&ZDT_X_Handle, &ZDT_X_InitStructure)` | 实例输出、CAN、地址 1～255 | 初始化驱动实例 |
| `ZDT_X_Enable(&motor, enable, sync)` | `enable`：0 禁用、1 使能；`sync`：0 立即、1 等同步 | 使能或禁用电机 |
| `ZDT_X_Stop(&motor, sync)` | 电机实例、同步标志 | 停止运动 |
| `ZDT_X_TriggerSync(can)` | 共享 CAN 句柄 | 触发已缓存的同步命令 |
| `ZDT_X_SetSpeed(&motor, direction, accelRPMs, speedDeciRPM, sync)` | 方向：0 顺时针/1 逆时针；加速度 RPM/s；转速 0.1 RPM；同步标志 | 发送速度模式命令，转速最大 3000 RPM |
| `ZDT_X_SetPosition(&motor, direction, accelRPMs, decelRPMs, speedDeciRPM, angleDeciDeg, mode, sync)` | 方向；加/减速度 RPM/s；转速 0.1 RPM；角度 0.1°；模式 0 相对目标/1 绝对/2 相对实时位置；同步标志 | 发送位置模式命令 |
| `ZDT_X_ReadSpeed(&motor)` | 电机实例 | 请求实时转速 |
| `ZDT_X_ReadPosition(&motor)` | 电机实例 | 请求实时位置 |
| `ZDT_X_DecodeReply(&motor, can, &header, data, &reply)` | 实例、接收 CAN、帧头、数据、解析输出 | 解码本实例命令应答或读数帧 |

| 字段 | 意义 |
| --- | --- |
| `ZDT_X_InitTypeDef.CAN` | 电机连接的 CAN 外设 |
| `ZDT_X_InitTypeDef.Address` | 实物地址 1～255 |
| `Reply.Code` / `Reply.Status` | 回复功能码 / 命令状态码 |
| `Reply.SpeedRPM` | 0x35 回复的有符号转速，RPM |
| `Reply.PositionDeg` | 0x36 回复的有符号实时角度，度 |

发送函数返回 `HAL_StatusTypeDef`。`HAL_OK` 表示已提交发送，`HAL_BUSY` 表示队列忙，`HAL_ERROR` 表示参数无效或底层发送失败。
