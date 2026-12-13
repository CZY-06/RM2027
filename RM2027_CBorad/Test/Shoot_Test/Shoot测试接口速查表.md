# Shoot 分组测试

当前优先进行云台限位读取。此目录保留后续 Shoot 测试入口，测试组包含下板 ID 5 的 M2006 运输拨盘和上板 ID 3（右）、ID 4（左）的两台无减速箱 M3508。两板通过 CAN1 交换意图和心跳。折叠与俯仰轴归云台测试。

| 板卡 | 当前测试能力 | 待实测内容 |
| --- | --- | --- |
| 下板 | 单独运行已接入的拨盘控制，UART1 报告 `SHOOT disc_id=5`；该测试不初始化底盘轮和 Yaw | 新分组的双板接线、输入与停车回归 |
| 上板 | 发送零电流并读取两台 C620 反馈，交替报告 `SHOOT wheel=RIGHT/LEFT` | 摩擦轮方向、目标转速、速度环参数与启停输入 |

后续从工程根目录使用 `pio run -c Test/Shoot_Test/platformio.ini -e cboard_lower -e cboard_upper` 编译。烧录时一次只选与实物相符的环境。当前上板的测试不让摩擦轮主动转动；本轮云台限位测试也不启用该目录。

上板接口为 `ShootObserve_Init(can, uart)` 和 `ShootObserve_Poll()`。下板复用现有 `ShootApp`，增加 `ShootTest_ParseFeedback()`、`ShootTest_Report()` 读取 ID 5 状态。
