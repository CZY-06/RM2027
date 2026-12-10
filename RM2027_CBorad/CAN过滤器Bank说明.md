# STM32F407 bxCAN 过滤器 Bank 说明

本文解释 STM32F407 的 CAN 过滤器 bank 是什么、CAN1 和 CAN2 如何共用它们，以及本工程为什么把 C620 电机反馈放在 bank 14 和 15。第一次接触 bxCAN 时，可以先把 bank 理解成 MCU 接收路径上的一组硬件筛选规则。

## 1. CAN 帧进入 MCU 后发生什么

CAN 总线上的每一帧都有标识符，也就是 CAN ID。STM32 收到帧后，bxCAN 可以先检查 ID、标准帧或扩展帧类型以及数据帧或远程帧类型，再决定是否把帧放入接收 FIFO。

这一步由硬件过滤器完成。应用程序通常从 FIFO0 或 FIFO1 读取通过过滤的帧。过滤器可以减少软件需要处理的无关消息，也能避免无关帧占满接收 FIFO。

过滤器只影响接收。它不会改变发送帧的 ID，也不会决定哪一块板能把帧发上总线。

## 2. Bank 是什么

STM32F407 的双 bxCAN 硬件共有 28 个可配置过滤器 bank，编号为 0 到 27。每个 bank 可以按不同格式配置，例如 ID 列表或 ID 掩码，也可以用 16 位或 32 位宽度匹配 CAN 标识信息。配置好的 bank 可以分配给 FIFO0 或 FIFO1。

一个 bank 不是单个 CAN ID。一个 bank 能容纳多少个匹配项取决于它选择的宽度和模式。当前底盘测试采用 16 位 ID 列表模式，因此一个 bank 中可以放四个标准帧 ID。

## 3. CAN1 和 CAN2 如何共享 Bank

STM32F407 的 CAN1 和 CAN2 共用这 28 个 bank。寄存器中的 `CAN2SB`，在 STM32 HAL 结构体中对应 `SlaveStartFilterBank`，设置 CAN2 从哪个 bank 开始使用。

本工程把分界点设为 14：

| Bank 编号 | 分配给 | 当前用途 |
| --- | --- | --- |
| 0～13 | CAN1 | 留给双 C 板之间的通信过滤规则 |
| 14～27 | CAN2 | 留给底盘电机等 CAN2 设备的过滤规则 |

`SlaveStartFilterBank = 14` 只设置资源分界。它不会自动创建 CAN1 的板间通信规则，也不会自动启用所有 bank。某个 CAN ID 只有匹配到已配置并激活的过滤器，才会按该规则进入 FIFO。

分界点属于同一颗 STM32 上的 CAN1/CAN2 控制器配置。另一块 C 板拥有自己的 STM32 和过滤器 bank，需要在那块板上独立配置接收规则。

## 4. 本工程的 Bank 14 和 15

底盘应用入口在 `Core/Src/main.c` 中把 `hcan2` 传给 `Classic_TestInit()`。过滤器配置位于 `Test/Classic_test/classic_test.c`。

### Bank 14 接收 ID 1～4

本工程使用 16 位列表模式，一个 bank 放四个标准帧 ID：

| 列表位置 | 标准 CAN ID | 含义 |
| --- | --- | --- |
| 1 | `0x201` | C620 电调 ID 1 反馈 |
| 2 | `0x202` | C620 电调 ID 2 反馈 |
| 3 | `0x203` | C620 电调 ID 3 反馈 |
| 4 | `0x204` | C620 电调 ID 4 反馈 |

代码中对应 `f.FilterBank = 14U`。M3508 驱动句柄提供各电机反馈 ID，代码左移 5 位后写入 HAL 的 16 位过滤器字段。这是 bxCAN 标准 ID 在过滤器寄存器中的对齐格式。

### Bank 15 接收 ID 5

拨弹电机 C610 的反馈 ID 是 `0x205`。Bank 15 的四个列表槽都填入 `0x205`，使该 bank 专门接受这个 ID。代码对应 `f.FilterBank = 15U`。

两组过滤器都指定进入 FIFO0，并由 `CAN2_RX0_IRQHandler` 和 HAL 的 FIFO0 接收回调处理。

## 5. 板间 CAN1 通信还要做什么

当前分配中，CAN1 的 bank 0～13 可用于双 C 板消息。之后实现板间通信时，每块板都需要完成以下工作：

1. 给板间协议分配标准或扩展 CAN ID。
2. 为需要接收的 ID 配置 CAN1 的过滤 bank，并选择 FIFO。
3. 启动 CAN1，并启用对应 FIFO 的接收通知。
4. 在接收回调中按 CAN 句柄区分 CAN1 和 CAN2，再按 CAN ID 分发消息。
5. 确保两块板对消息 ID、数据布局、更新周期和超时行为使用一致约定。

CAN1、CAN2 的 bank 划分只存在于每块 MCU 内部。两块板之间真正通信仍需接好 CAN 收发器的 CAN_H、CAN_L 和参考地，并保证总线速率一致。

## 6. 常见误解

| 误解 | 正确理解 |
| --- | --- |
| Bank 14 就是电调 ID 14 | Bank 是 MCU 内的过滤规则组。电调 ID 1～4 的反馈可以放在 bank 14。 |
| 分给 CAN1 的 bank 已经能收板间消息 | 分界只划分资源。还要为板间 CAN ID 配置并激活过滤规则。 |
| 配置过滤器会影响发送 | 过滤器筛选接收帧。发送使用 CAN 发送邮箱和发送函数。 |
| 两块板共享同一组 bank 编号配置 | 每颗 STM32 各有一套独立硬件 bank，双方需要分别配置。 |
| CAN2 可以使用任意 bank | CAN2 只能使用从 `SlaveStartFilterBank` 指定的起始编号到 bank 27。 |
| 每个 bank 只能匹配一个 ID | 匹配数量取决于 16/32 位宽度和列表/掩码模式。 |

## 7. 修改 Bank 配置时检查这些内容

- CAN1 与 CAN2 配置使用一致的 `SlaveStartFilterBank` 分界值。
- CAN1 的 `FilterBank` 小于分界值。
- CAN2 的 `FilterBank` 大于或等于分界值，且不超过 27。
- 每个激活的 bank 设置正确的 ID 类型、列表或掩码模式、16/32 位宽度和目标 FIFO。
- CAN ID 在列表槽中的排列与接收代码的解码范围一致。
- 配置过滤器之前完成 CAN 外设初始化，并在开始接收前调用 `HAL_CAN_ConfigFilter()`。
- CAN1、CAN2 都有接收功能时，NVIC、FIFO 通知和回调分发都要覆盖对应句柄。

## 8. 本工程当前设置速查

| 配置项 | 当前值 |
| --- | --- |
| C620 底盘电机总线 | CAN2 |
| 双 C 板通信总线 | CAN1，协议收发代码待实现 |
| CAN2 起始 Bank | 14 |
| CAN2 电机反馈 Bank | 14、15 |
| Bank 14 | 标准帧列表 `0x201`～`0x204`，FIFO0 |
| Bank 15 | 标准帧列表 `0x205`，FIFO0 |
| CAN1 可用 Bank 范围 | 0～13 |

## 参考资料

- STMicroelectronics，《RM0090 Reference manual》，STM32F405/407/415/417/427/437/429/439 参考手册，bxCAN 章节中的过滤器组织、过滤器寄存器和 CAN2 起始 bank 说明。
- [ST 官方 STM32F407 参考手册 PDF](https://www.st.com/resource/en/reference_manual/rm0090-stm32f407-advanced-armbased-32bit-mcus-stmicroelectronics.pdf)
- 本工程实现：[Classic_test 初始化与过滤器配置](Test/Classic_test/classic_test.c)、[应用 CAN 句柄绑定](Core/Src/main.c)、[CAN 中断入口](Core/Src/stm32f4xx_it.c)。
