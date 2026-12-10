# RM2027

RM2027 机器人嵌入式控制工程，按控制板分别维护 STM32 固件。目前仓库包含 RoboMaster 开发板 C 型工程和 DM-MC02 工程。各控制模块、配置和开发记录放在对应工程目录中，调车参数以实车标定结果为准。

## 工程概览

| 控制板 | 工程目录 | 主控 | 当前工程内容 | 构建入口 |
|---|---|---|---|---|
| RoboMaster 开发板 C 型 | [`RM2027_CBorad/`](RM2027_CBorad/) | STM32F407IGH6 | 四轮底盘测试、C620 电机反馈与速度控制、DT7/DR16 和 ET08/RF206S 遥控器、键盘调试接口 | STM32CubeIDE 或 PlatformIO |
| DM-MC02 | [`RM2027_MC02/`](RM2027_MC02/) | STM32H723VGTx | FDCAN、M3508 驱动和四轮全向底盘速度解算/闭环框架 | STM32CubeIDE |

两个工程可以独立构建和烧录。修改某块控制板时，请先进入对应目录，不要把一个工程的 CubeMX 配置或生成文件覆盖到另一个工程。

## C 板工程

C 板工程目录为 [`RM2027_CBorad/`](RM2027_CBorad/)，CubeMX 配置文件为 `RM2027_CBorad.ioc`。

- `Core/` 和 `Drivers/` 包含 STM32CubeMX 生成代码及 STM32F4 HAL/CMSIS。
- `Motor_Drivers/` 放置 M2006、M3508、GM6020、达妙 J4310/J4340 和 ZDT X42S V2 电机驱动及调用指南。
- `Wheel_kinematics/` 放置麦轮、全向轮运动解算。
- `RC_Control_Computation/` 放置 DT7/DR16、ET08/RF206S 解码和遥控器输入接口。
- `Chassis_Control/`、`PID/` 放置底盘速度控制和通用 PID。
- `Test/Classic_test/` 放置底盘联调、键盘控制网页及其使用指南。

当前步兵底盘配置记录为四台 M3508 + C620，电调 ID 为右前 1、左前 2、左后 3、右后 4；拨弹机构为 M2006 + C610，电调 ID 为 5。减速比、轮径、方向和控制参数应结合实际安装及测试记录核对。

### 构建与烧录

**STM32CubeIDE**

1. 在 STM32CubeIDE 中导入 `RM2027_CBorad` 目录下的现有 STM32 工程。
2. 选择 `Debug` 或 `Release` 配置并执行 Build。
3. 连接调试器后使用 CubeIDE 的 Debug/Run 流程下载程序。

**VS Code + PlatformIO**

1. 在 VS Code 中打开 `RM2027_CBorad` 目录。
2. 选择 `cboard_classic` 环境。
3. 执行构建或烧录。

也可以在该目录终端运行：

```bash
pio run -e cboard_classic
pio run -e cboard_classic -t upload
pio device monitor --port /dev/ttyACM0 --baud 115200
```

`/dev/ttyACM0` 需按电脑实际枚举的串口设备替换。当前 `platformio.ini` 配置 CMSIS-DAP 烧录，串口监视默认 115200 bit/s。第一次连接设备时，检查操作系统是否允许当前用户访问调试器和串口。

遥控器接收与调用方式见 [`RC_Control_Computation/README.md`](RM2027_CBorad/RC_Control_Computation/README.md)，键盘页面见 [`键控网页使用指南`](RM2027_CBorad/Test/Classic_test/键控网页使用指南.md)，PID 和 VOFA+ 调试见 [`VOFA+ 波形观察与 PID 调参指南`](RM2027_CBorad/PID/VOFA+波形观察与PID调参指南.md)。

## MC02 工程

MC02 工程目录为 [`RM2027_MC02/`](RM2027_MC02/)，CubeMX 配置文件为 `RM2027_MC02.ioc`。工程以 STM32H723VGTx 为目标，当前启用 FDCAN1 和四台 M3508 的底盘控制框架。底盘接口定义在 `Core/Inc/omni_chassis.h`，实现位于 `Core/Src/omni_chassis.c`。

使用 STM32CubeIDE 导入 `RM2027_MC02` 工程后，可在 IDE 中构建和下载。首次接车前，需要在 `Core/Src/main.c` 中填写实车轮半径、中心距、减速比、转速上限、PI 参数、电机方向和限流值。示例中的机械参数和 PI 参数默认为零，参数未填写前底盘不会初始化运行。

## 调试和安全

- 首次上电调试时先架空车轮，确认电机 ID、轮位、反馈方向和急停行为，再进行落地测试。
- 轮速、限流、PID、遥控器超时和运动学方向都与具体机械装配及接线有关。调整后应先低速验证，并记录可复现的参数。
- 遥控器离线、控制指令超时或电机反馈异常时，应让底盘进入停车状态。测试期间不要用断点暂停正在运动的控制循环。
- `Test/` 下的页面和代码用于调试验证，部署前确认当前构建配置选择了预期的应用入口。

## 资料索引

- [C 板底盘速度环接口速查表](RM2027_CBorad/Chassis_Control/底盘速度环接口速查表.md)
- [C 板遥控器接口速查表](RM2027_CBorad/RC_Control_Computation/遥控器接口速查表.md)
- [C 板 PID 接口速查表](RM2027_CBorad/PID/PID接口速查表.md)
- [C 板轮组运动解算说明](RM2027_CBorad/Wheel_kinematics/README.md)
- [电机驱动调用指南和接口速查表](RM2027_CBorad/Motor_Drivers/)
- [Classic_test 接口速查表](RM2027_CBorad/Test/Classic_test/Classic_test接口速查表.md)

## 许可

仓库根目录的 [`LICENSE`](LICENSE) 为 Apache License 2.0。STM32 HAL、CMSIS 等第三方组件保留其各自目录中的许可声明。
