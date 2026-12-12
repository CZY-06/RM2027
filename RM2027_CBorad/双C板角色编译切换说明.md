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
pio run -e cboard_upper
pio run -e cboard_upper -t upload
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

## 运行时单测

`cboard_lower` 上电联动，UART1 发送 C、G、D 或 A 可切换单测或联动。上板为 `cboard_upper`。详细说明见 [双板应用入口](Applacation/README.md)。
