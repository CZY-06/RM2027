# Classic_test 接口速查表

| 接口 | 参数意义 | 用途 |
| --- | --- | --- |
| `Classic_TestInit(&hcan2)` | 已初始化的 CAN2 句柄 | 初始化 ID1～4 底盘电机、CAN2 过滤器 bank 14/15 和反馈接收；返回 HAL 状态 |
| `Classic_TestPoll()` | 无参数 | 主循环调用，处理键盘/遥控仲裁、运动解算、四轮速度环和 CAN 输出 |
| `Classic_VofaPoll()` | 无参数 | 主循环调用，发送所选轮位 JustFloat 波形 |
| `classic_status` | 只读运行状态 | 查看控制来源、反馈、目标、CAN 和键盘诊断 |
| `classic_request` | 写 1～4 或 255 | 请求对应 ID 单轮 500 ms 固定电流测试，或请求停止 |

## 当前常用状态字段

| 字段 | 意义 |
| --- | --- |
| `Source` | 0 空闲、1 遥控、2 键盘、3 单轮测试 |
| `OnlineMask` | CAN 反馈位图，低四位对应底盘 ID1～4 |
| `TargetRPM[4]` | 四轮目标转子 rpm，顺序为右前、左前、左后、右后 |
| `QueuedCurrent[4]` | 最近成功提交的四轮 C620 电流给定 |
| `Feedback[5]` | ID1～5 的反馈，包含转子 rpm 和电流 |
| `Stopping` | 三帧零电流停车流程状态 |

VOFA 默认观察 ID1。通过 `VOFA_MOTOR_INDEX` 在源码中选轮位；`CLASSIC_VOFA_ENABLED` 为 1 时输出 JustFloat，为 0 时输出原文本。
