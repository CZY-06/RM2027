# PID 接口速查表

## 通用 PID 函数

| 函数 | 参数意义 | 用途 |
| --- | --- | --- |
| `PID_StructInit(&PID_InitStructure)` | `PID_InitStructure`：`PID_InitTypeDef` 配置结构体 | 填零增益及默认限幅 |
| `PID_Init(&PID_Handle, &PID_InitStructure)` | `PID_Handle`：独立句柄；`PID_InitStructure`：PID 配置 | 校验并初始化，返回 `bool` |
| `PID_Reset(&handle)` | PID 句柄 | 清积分和算法历史，保留配置 |
| `PID_Calculate(&handle, target, feedback, elapsedS)` | 目标、反馈、周期秒数 | 无前馈计算，返回限幅输出 |
| `PID_CalculateWithFeedforward(&handle, target, feedback, ff, elapsedS)` | 目标、反馈、输出单位前馈、周期秒数 | 带前馈计算，返回限幅输出 |
| `PID_ApplyOutputFeedback(&handle, appliedOutput, elapsedS)` | 最终执行输出、周期秒数 | 外部限流后回算积分，返回 `bool`，每周期最多一次 |
| `PID_TrackOutput(&handle, target, feedback, output)` | 目标、反馈、外部给定 | 用外部给定预置积分，衔接手动/自动控制 |

## 底盘速度环函数

| 函数 | 参数意义 | 用途 |
| --- | --- | --- |
| `Chassis_SpeedControl_StructInit(&Chassis_SpeedControl_InitStructure)` | 速度环配置输出 | 当前默认 Kp=8、Ki=10、Kd=0，电流限幅 10000，积分限幅 3000 |
| `Chassis_SpeedControl_Init(&Chassis_SpeedControl_Handle, &Chassis_SpeedControl_InitStructure)` | 单轮句柄、速度环配置 | 初始化一个独立轮位 |
| `Chassis_SpeedControl_Reset(&handle)` | 单轮句柄 | 停车、换向或失联时清历史 |
| `Chassis_SpeedControl_Update(&handle, targetRPM, measuredRPM, elapsedS)` | 目标/反馈转子 rpm、周期秒数 | 计算 C620 电流给定 |
| `Chassis_SpeedControl_UpdateWithFeedforward(&handle, targetRPM, measuredRPM, ff, elapsedS)` | 目标/反馈 rpm、C620 前馈、周期秒数 | 带前馈计算轮速环 |
| `Chassis_SpeedControl_ApplyOutputFeedback(&handle, appliedCurrent, elapsedS)` | 最终电流给定、周期秒数 | 将下游限幅结果回传 PID |

## 优化配置字段

字段位于 `PID_InitTypeDef.Optimization` 或底盘配置的同名成员内。过滤时间单位为秒，积分阈值使用输入误差单位，当前底盘误差单位为 rpm。

| 字段 | 意义 | 启用条件 |
| --- | --- | --- |
| `FeedbackFilterTimeS` | 反馈低通时间常数 | 大于 0 |
| `DerivativeFilterTimeS` | D 项低通时间常数 | 大于 0 且 Kd 大于 0 |
| `OutputFilterTimeS` | 输出低通时间常数 | 大于 0 |
| `VariableIntegralLow` | 完整积分误差阈值 | 与 High 配对 |
| `VariableIntegralHigh` | 停止积分误差阈值 | 大于 Low；0 关闭 |
| `IntegralSeparationThreshold` | 积分分离阈值 | 大于 0 |
| `SeparationMode` | 大误差时冻结或清除积分 | FREEZE 或 CLEAR |
| `DerivativeOnMeasurement` | true 微分反馈，false 微分误差 | Kd 大于 0 时生效 |
| `FeedforwardEnabled` | 允许叠加外部前馈 | 使用 WithFeedforward 并提供 ff |
| `AntiWindup` | 内部抗饱和方式 | CONDITIONAL、NONE、BACK_CALCULATION |
| `BackCalculationGain` | 内外部回算增益，单位 1/s | 内部回算模式要求大于 0 |

## 当前状态

四轮各用一个速度 PI 实例。条件积分抗饱和已启用，滤波、变速积分、积分分离、微分、前馈和回算默认关闭。VOFA+ 数据接口见 [VOFA+ 调参指南](VOFA+波形观察与PID调参指南.md)。
