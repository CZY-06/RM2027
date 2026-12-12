# 双 C 板角色编译切换说明

工程通过编译期宏选择程序运行的板卡角色。两块 C 板分别编译和烧录各自的固件。修改角色后，需要重新编译并烧录对应的板卡。

## 角色分配

| 角色值 | 宏名称 | 板卡 | 计划负责的电机 | 当前已接入的功能 |
| --- | --- | --- | --- | --- |
| 1 | `RM2027_ROLE_LOWER` | 底盘 C 板 | 底盘四个 M3508、拨弹 M2006、Yaw DM4310 | 遥控器、四轮速度闭环和 Yaw 遥控测试 |
| 2 | `RM2027_ROLE_UPPER` | 云台 C 板 | 折叠和 Pitch DM4310、左右摩擦轮 M3508 | 折叠电机反馈读取和手动行程观察 |

拨弹、Pitch 和摩擦轮的测试控制仍需接入。CAN1 的板间通信逻辑也需要后续实现。

## 如何切换

打开 `Core/Inc/Board_Config.h`，修改 `RM2027_BOARD_ROLE`。默认值是角色 1。

编译底盘 C 板时使用：

```c
#define RM2027_BOARD_ROLE RM2027_ROLE_LOWER
```

编译云台 C 板时使用：

```c
#define RM2027_BOARD_ROLE RM2027_ROLE_UPPER
```

两个角色宏对应的值分别为 `1U` 和 `2U`，也可直接填写数字。建议使用宏名称，阅读代码时更容易识别板卡用途。

1. 修改 `Board_Config.h` 为目标角色并保存。
2. 使用 STM32CubeIDE 或 PlatformIO 重新编译工程。
3. 将调试器连接到对应的 C 板，烧录刚编译的固件。
4. 烧录另一块板时，切换角色并再次编译，然后连接另一块板烧录。

PlatformIO 命令示例：

```bash
pio run -e cboard_classic
pio run -e cboard_classic -t upload
```

角色选择发生在编译阶段。已烧录的板卡不会因为电脑上修改了头文件而改变角色，需要重新编译并烧录。

## 配置头文件的实现

`Core/Inc/Board_Config.h` 中定义了两个角色，并检查选择是否有效：

```c
#define RM2027_ROLE_LOWER 1U
#define RM2027_ROLE_UPPER 2U

#define RM2027_BOARD_ROLE RM2027_ROLE_LOWER

#if (RM2027_BOARD_ROLE != RM2027_ROLE_LOWER) && \
    (RM2027_BOARD_ROLE != RM2027_ROLE_UPPER)
#error "RM2027_BOARD_ROLE must be 1 or 2"
#endif
```

预处理器会在 C 文件编译前计算 `#if` 条件。选择其他数值时，`#error` 会使编译终止并显示错误信息。

## 初始化与主循环的实现

`Core/Src/main.c` 引入配置头文件，并根据角色选择初始化入口。下面是当前实现的简化代码：

```c
#include "Board_Config.h"

#if RM2027_BOARD_ROLE == RM2027_ROLE_LOWER
/* 配置遥控器后初始化底盘测试。 */
if (RC_Init(&RC_InitStructure) != HAL_OK) Error_Handler();
if (Classic_TestInit(&hcan2) != HAL_OK) Error_Handler();
if (Gimbal_YawTestInit(&hcan2) != HAL_OK) Error_Handler();
#else
/* 初始化折叠电机角度观察。 */
if (Gimbal_TestInit(&hcan2, &huart1) != HAL_OK) Error_Handler();
#endif
```

主循环也使用相同的条件，调用对应测试模块：

```c
#if RM2027_BOARD_ROLE == RM2027_ROLE_LOWER
RC_Poll();
Classic_TestPoll();
Gimbal_YawTestPoll(Classic_TestKeyboardOverride());
#if CLASSIC_VOFA_ENABLED
Classic_VofaPoll();
#else
PollSerialDiagnostics();
#endif
#else
Gimbal_TestPoll();
#endif
```

`#if`、`#else` 和 `#endif` 是预处理指令，编译器只会编译当前条件对应的代码分支。后续添加拨弹、Pitch、摩擦轮测试时，应将其初始化和周期处理接入相应角色的分支。

## CAN2 接收回调的实现

HAL 使用 `HAL_CAN_RxFifo0MsgPendingCallback` 处理 CAN FIFO0 接收中断。当前两个测试文件分别实现了这个函数，通过角色宏确保最终只编译对应角色的一个定义：

```c
/* Test/Classic_test/classic_test.c */
#if RM2027_BOARD_ROLE == RM2027_ROLE_LOWER
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *can)
{
    /* 读取并处理底盘电调反馈。 */
}
#endif
```

```c
/* Test/Gimbal_Test/gimbal_test.c */
#if RM2027_BOARD_ROLE == RM2027_ROLE_UPPER
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *can)
{
    /* 读取并处理折叠电机反馈。 */
}
#endif
```

两段是展示结构的简化代码，实际反馈解析请查看对应源文件。同一角色内增加电机时，需要在该角色已有的回调中按 CAN ID 分发反馈，或将回调集中分发给各模块处理。

## CAN 总线与角色的关系

两块板分别使用各自的 CAN2 连接本板电机，CAN1 规划用于板间通信。每块板的 CAN2 是否属于独立总线由实际接线决定。

| 当前角色 | CAN2 接收过滤器 | 当前处理的反馈 |
| --- | --- | --- |
| 角色 1 | bank 14、15 接收 `0x201` 至 `0x205`，bank 16 接收 `0x006` | 四个底盘电机、ID 5 电调和 Yaw 反馈 |
| 角色 2 | bank 14，接收 Master ID `7`、`8` | 折叠电机 Master ID `7` |

接收过滤器控制 MCU 接收哪些帧。添加电机时还需检查它们在各自总线上的收发 ID，并扩展对应过滤器和反馈分发逻辑。
