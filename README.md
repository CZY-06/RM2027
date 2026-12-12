# RM2027

RM2027 机器人电控工程包含两套 STM32 项目。当前实车采用两块 RoboMaster C 型开发板，下板控制四轮全向底盘、Yaw 轴和乒乓球运输拨盘，上板用于折叠轴位置观察。DM-MC02 工程单独维护。

**快速入口**　[C 板模块导航与接口速查](RM2027_CBorad/README.md) · [当前工程进度](RM2027_CBorad/当前工程进度情况.md) · [遥控与键盘映射](RM2027_CBorad/Applacation/远程控制接口速查表.md) · [现场问题记录](RM2027_CBorad/工程问题记录.md)

## 工程与验证状态

| 工程 / 固件 | 主控 | 职责与进展 |
| --- | --- | --- |
| C 型下板 · `cboard_lower`（默认） | STM32F407IGH6 | 三个模块共用本板 CAN2。Yaw 遥控转动和运输拨盘起转已分别通过实车测试。合并后的三模块联动、新拨杆映射和模式切换待实车回归。 |
| C 型上板 · `cboard_upper` | STM32F407IGH6 | 已实现折叠轴失能状态下的位置观察，待回读实物 ID、核对反馈和手动行程。[折叠轴验证记录](RM2027_CBorad/Pending/Gimbal/折叠轴验证记录.md) |
| [DM-MC02](RM2027_MC02/) | STM32H723VGT6 | 已配置经典 CAN 模式的 FDCAN1，包含四台 M3508 的全向底盘闭环框架。当前轮半径等标定参数为零，启动代码会跳过底盘初始化。[MC02 应用入口](RM2027_MC02/Core/Src/main.c) |

两块 C 板各用 CAN2 接本板电机，CAN1 留作板间通信，目前业务报文收发待接入。下板四台 M3508 + C620 的 ID 依次是右前 1、左前 2、左后 3、右后 4；运输拨盘使用 ID 5 的 M2006 + C610；Yaw 使用 DM-J4310-2EC，CAN_ID 和 Master ID 均为 6。完整轮系参数及实测记录见[工程进度](RM2027_CBorad/当前工程进度情况.md)。

## C 板代码从哪里看

| 要做的事 | 模块分工与文档 |
| --- | --- |
| 调用底盘、云台或拨盘 | `Applacation/` 提供初始化和轮询入口，下板调度负责启动 CAN2 并分发反馈。[应用调用顺序](RM2027_CBorad/Applacation/README.md) · [Classic](RM2027_CBorad/Applacation/Classic/Classic接口速查表.md) · [Gimbal](RM2027_CBorad/Applacation/Gimbal/Gimbal接口速查表.md) · [Shoot](RM2027_CBorad/Applacation/Shoot/Shoot接口速查表.md) |
| 修改遥控器、键盘或拨杆映射 | `RC_Control_Computation/` 接收和解码遥控器帧，生成共用输入快照。`Applacation/OperatingMode.c` 选择控制来源并分配摇杆。[输入接口](RM2027_CBorad/RC_Control_Computation/Remote_Control_test.md) · [远程控制与待实现功能](RM2027_CBorad/Applacation/远程控制接口速查表.md) |
| 修改底盘解算或速度控制 | `Wheel_kinematics/` 将车体速度换算为各轮速度；`Extern/Classic/` 使用每轮独立的速度 PI 计算电流给定。[全向轮接口](RM2027_CBorad/Wheel_kinematics/OmniWheel接口速查表.md) · [底盘速度环](RM2027_CBorad/Extern/Classic/底盘速度环接口速查表.md) · [通用 PID](RM2027_CBorad/PID/PID接口速查表.md) |
| 接入电机或检查 CAN 报文 | `Motor_Drivers/` 按型号封装总线、地址和协议；`Extern/` 保存机构执行逻辑。[按电机型号查接口](RM2027_CBorad/README.md#电机驱动) · [执行层说明](RM2027_CBorad/Extern/README.md) |
| 调试或验证新机构 | `Test/` 保留键控网页、测试说明及兼容头文件；上板待实测的折叠轴代码位于 `Pending/Gimbal/`。[键控网页指南](RM2027_CBorad/Test/Classic_test/键控网页使用指南.md) · [VOFA+ 调参指南](RM2027_CBorad/PID/VOFA+波形观察与PID调参指南.md) |

## 构建与烧录

**PlatformIO（C 板）**　在仓库根目录进入 C 板工程，可先同时编译两份固件：

```bash
cd RM2027_CBorad
pio run -e cboard_lower -e cboard_upper
```

烧录时按当前连接的物理板选择一条命令：

| 已连接的板 | 烧录命令 |
| --- | --- |
| 下 C 板 | `pio run -e cboard_lower -t upload` |
| 上 C 板 | `pio run -e cboard_upper -t upload` |

工程使用 CMSIS-DAP 下载，UART1 诊断波特率为 115200。下板在同一份固件中支持联动和单项测试。当前 ET08 六态配置能区分 B/C 三档，A/D 的独立中位码值仍待实物确认。[PlatformIO 配置](RM2027_CBorad/platformio.ini) · [控制模式说明](RM2027_CBorad/Applacation/远程控制接口速查表.md)

**STM32CubeIDE**　导入 `RM2027_CBorad` 或 `RM2027_MC02` 作为独立工程，选择 Debug 或 Release 构建。C 板使用 `Board_Config.h` 选择板卡角色。MC02 接车前需填写轮半径、中心距、减速比、转速上限、方向、PI 参数和限流值。[C 板角色配置](RM2027_CBorad/Core/Inc/Board_Config.h) · [MC02 底盘接口](RM2027_MC02/Core/Inc/omni_chassis.h)

## 许可

项目采用 [Apache License 2.0](LICENSE)。STM32 HAL、CMSIS 等第三方组件保留其各自的许可声明。
