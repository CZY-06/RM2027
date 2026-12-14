# RM2027

RM2027 机器人嵌入式控制工程，当前使用两块 RoboMaster C 型开发板。下板负责四轮全向底盘、Yaw 轴和乒乓球运输拨盘，上板负责后续接入的折叠轴、俯仰轴及两台摩擦轮。两板通过 CAN1 通信，各板的电机连接本板 CAN2。

仓库同时保留 DM-MC02 工程，供后续 STM32H723 平台适配。工程状态更新于 **2026 年 12 月 13 日**。

**快速入口**　[单 DAP 自动升级双 C 板](RM2027_CBorad/CanUpdate/README.md) · [模块导航与接口速查](RM2027_CBorad/README.md) · [当前工程进度](RM2027_CBorad/当前工程进度情况.md) · [远程控制规则](RM2027_CBorad/Applacation/Remote_Control/远程控制接口速查表.md) · [云台限位读取](RM2027_CBorad/Test/Gimbal_Test/云台限位读取接口速查表.md) · [现场问题记录](RM2027_CBorad/工程问题记录.md)

## 当前进展

当前优先完成折叠轴与俯仰轴的限位位置读取。边界测量完成后，再接入升起、折叠、俯仰以及定量吐球动作。

| 功能 | 当前实现 | 验证状态 |
| --- | --- | --- |
| 四轮底盘 | 全向轮解算、四轮独立速度 PI、遥控与键盘请求、反馈超时停车 | 有此前的起转及方向测试记录，合并后的控制分配待实车回归 |
| Yaw | J4310 MIT 模式，参数读取、位置目标、回中保持和使能管理 | 此前已实车确认右杆带动轴转动；新版右杆/鼠标分配待回归 |
| 运输拨盘 | M2006 + C610 反馈和速度 PI；保留已有单电机测试实现 | 此前已实车起转，最新应用等待定量行程标定，当前输出零电流 |
| 折叠与俯仰 | 上板测试可分别读回 PMAX、原始位置和手动移动范围 | 尚待实车确认地址、边界和方向 |
| 摩擦轮 | 上板右 ID 3、左 ID 4 的无减速箱 M3508 实例配置及反馈观察 | 尚待实车确认方向、转速和控制参数 |
| 双板 CAN1 通信 | 周期意图、心跳、版本校验、100 ms 超时归零 | 报文模拟验证和编译通过，双板链路待实测 |
| 新遥控与键鼠规则 | A 切换来源，B/C/D 生成自转、摩擦轮、吐球和姿态请求 | 输入模拟验证通过，新动作等待测量结果 |
| IMU、自稳与底盘跟随 | 保留后续接口规划 | 尚未接入闭环 |

**编译通过和模拟验证分别记录；新动作的实车效果以现场记录为准。** 详细状态见[工程进度](RM2027_CBorad/当前工程进度情况.md)。

## 仓库结构

```text
RM2027/
├── README.md
├── RM2027_CBorad/                  C 型开发板工程
│   ├── Core/                      外设初始化、启动和板卡入口
│   ├── Applacation/
│   │   ├── Board/                 上下板初始化、调度、CAN2 反馈分发
│   │   ├── Remote_Control/        控制源选择、键鼠解析和输入权限
│   │   ├── Classic/               底盘应用接口
│   │   ├── Gimbal/                云台应用接口
│   │   └── Shoot/                 运输拨盘应用接口
│   ├── Extern/                    已有实车验证基础的机构执行模块
│   │   ├── Classic/               四轮控制与单轮速度环
│   │   ├── Gimbal/                Yaw 执行
│   │   ├── Shoot/                 M2006 运输拨盘执行
│   │   └── Common/                CAN 发送完成跟踪
│   ├── Letter/                    UART1 文本状态格式化与输出
│   ├── TWO_Borad_Connect/          双板 CAN1 协议
│   ├── RC_Control_Computation/    DT7/ET08 接收、解码和操纵快照
│   ├── Motor_Drivers/             分型号的电机实例与协议封装
│   ├── Wheel_kinematics/          全向轮、麦克纳姆轮正逆解
│   ├── PID/                       通用 PID
│   ├── Test/                      待验证机构、测试配置和调试页面
│   ├── Drivers/                   STM32 HAL 与 CMSIS
│   └── platformio.ini             上下板构建目标
└── RM2027_MC02/                    DM-MC02 / STM32H723 工程
```

目录名按当前工程保留为 `Applacation` 和 `TWO_Borad_Connect`。各模块采用 `.c` 实现、`.h` 接口和中文 `.md` 说明。接口通常通过 `*_StructInit()` 填写默认配置，再由 `*_Init()` 绑定实例。[完整接口导航](RM2027_CBorad/README.md)

## 双 C 板与电机分配

两块 C 板主控均为 **STM32F407IGH6**。CAN1 是板间链路，CAN2 是各自的电机总线；下表中的相同 ID 分属不同 CAN2 总线。

| 板卡 | 机构 | 电机与驱动器 | CAN_ID / 电调 ID | Master ID |
| --- | --- | --- | --- | --- |
| 下板 | 右前轮 | M3508 + C620 | 1 | — |
| 下板 | 左前轮 | M3508 + C620 | 2 | — |
| 下板 | 左后轮 | M3508 + C620 | 3 | — |
| 下板 | 右后轮 | M3508 + C620 | 4 | — |
| 下板 | 运输拨盘 | M2006 + C610 | 5 | — |
| 下板 | Yaw | DM-J4310-2EC | 6 | 6 |
| 上板 | 折叠轴 | DM-J4310-2EC | 1 | 1 |
| 上板 | 俯仰轴 | DM-J4310-2EC | 2 | 2 |
| 上板 | 右摩擦轮 | 无减速箱 M3508 + C620 | 3 | — |
| 上板 | 左摩擦轮 | 无减速箱 M3508 + C620 | 4 | — |

底盘轮径 **152 mm**，轮心到车体中心距离 **250 mm**，传动比 **268/17**。摩擦轮按无减速箱配置，直接使用转子转速。运输拨盘现场提供的传动比为 19:1，所附 M2006 P36 手册为 36:1，该项仍需结合实物型号确认；此前拨盘测试直接使用 C610 的转子 RPM 闭环。[上板电机配置](RM2027_CBorad/Test/Upper_Board/上板电机接口速查表.md)

## 封装与数据流

下板主循环通过共用输入快照生成本轮控制意图，三个应用调用各自执行模块。CAN2 的启动与接收由板卡调度统一管理，避免不同模块重复配置总线。

```mermaid
flowchart TD
    RC[ET08 / DT7 接收与解码] --> Input[操纵输入快照]
    Keyboard[UART1 键盘鼠标] --> Control[Remote_Control 输入仲裁]
    Input --> Control
    Control --> Board[下板应用调度]
    Board --> Classic[Classic 底盘]
    Board --> Gimbal[Gimbal Yaw]
    Board --> Shoot[Shoot 运输拨盘]
    Classic --> Execute[Extern 执行模块]
    Gimbal --> Execute
    Shoot --> Execute
    Execute --> CAN2[下板 CAN2 电机]
    CAN2 --> Board
    Board --> Link[TWO_Borad_Connect / CAN1]
    Link --> Upper[上板意图接收与状态报告]
    Board --> Letter[Letter 串口状态输出]
```

| 修改内容 | 入口 |
| --- | --- |
| 上下板调度、初始化顺序 | [Board 接口速查表](RM2027_CBorad/Applacation/Board/板卡调度接口速查表.md) |
| 遥控与键鼠、A/B/C/D 功能 | [远程控制接口速查表](RM2027_CBorad/Applacation/Remote_Control/远程控制接口速查表.md) |
| Classic、Gimbal、Shoot 的应用调用 | [Classic](RM2027_CBorad/Applacation/Classic/Classic接口速查表.md) · [Gimbal](RM2027_CBorad/Applacation/Gimbal/Gimbal接口速查表.md) · [Shoot](RM2027_CBorad/Applacation/Shoot/Shoot接口速查表.md) |
| 车体系速度与轮速 | [全向轮接口](RM2027_CBorad/Wheel_kinematics/OmniWheel接口速查表.md) · [麦克纳姆轮接口](RM2027_CBorad/Wheel_kinematics/MecanumWheel接口速查表.md) |
| 速度 PI、滤波与抗饱和 | [单轮速度环](RM2027_CBorad/Extern/Classic/底盘速度环接口速查表.md) · [通用 PID](RM2027_CBorad/PID/PID接口速查表.md) |
| 电机协议 | [分型号接口导航](RM2027_CBorad/README.md#电机驱动) |
| 双板意图、状态和超时 | [TWO_Borad_Connect 接口速查表](RM2027_CBorad/TWO_Borad_Connect/TWO_Borad_Connect接口速查表.md) |
| 串口文本状态 | [Letter 说明](RM2027_CBorad/Letter/README.md) |

## 当前远程控制约定

| 输入 | 预期行为 |
| --- | --- |
| A 上位 | 遥控模式，左杆控制底盘前后、横移；右杆横向控制 Yaw |
| A 下位 | 键盘鼠标模式，W/S/A/D 控制底盘平移，鼠标水平控制 Yaw |
| 右杆上下 / 鼠标垂直 | 上板确认云台实际升起后，允许产生俯仰请求 |
| B 上位 | 请求小陀螺和摩擦轮；摩擦轮须满足云台实际升起条件 |
| C 中位 | 在 B 上位、云台实际升起、摩擦轮实际就绪时，请求 1 球 |
| C 上位 | 同样前提下请求 4 球，保持档位不会重复触发 |
| D 下位 / 上位 | 请求折叠 / 升起 |
| 遥控掉线或 `!` 急停 | 撤销运动请求；`x` 解除串口急停并释放按键 |

折叠、升起、俯仰和定量吐球的执行参数仍待测量。上板尚未发布经过实测确认的 `Raised`、`FrictionReady`，所以对应动作保持禁止；当前正式应用让拨盘保持零电流。输入请求与实际机构到位状态分别处理。[完整规则及键鼠协议](RM2027_CBorad/Applacation/Remote_Control/远程控制接口速查表.md)

未来的 IMU 工作包括按云台朝向确定底盘前方、底盘跟随，以及自转时的云台自稳。当前使用原车体系，尚未接入这些闭环。

## 构建与烧录

### 单 DAP 自动升级双 C 板

已安装自动升级版时，断开执行机构动力，保持两板供电和 CAN1 连接。将同一只 Horco DAP 的 SWD 和串口接到下板，关闭占用串口的程序，然后从仓库根目录运行以下命令。

```sh
cd RM2027_CBorad
./flash
```

脚本构建键鼠联调版，先经下板转发更新上板，再经 SWD 更新下板。日常升级无需按复位键。`./flash check` 只构建和校验镜像。首次安装、双 DAP 选择和故障恢复见[升级指南](RM2027_CBorad/CanUpdate/README.md)。

> **已安装引导程序的板卡请继续用 `./flash`。** 下方常规工程及测试工程的 `-t upload` 会覆盖引导程序。

### 常规上下板固件

在仓库根目录进入 C 板工程，同时编译两份固件：

```bash
cd RM2027_CBorad
pio run -e cboard_lower -e cboard_upper
```

按连接的物理板选择烧录命令：

| 连接的板卡 | 命令 |
| --- | --- |
| 下 C 板 | `pio run -e cboard_lower -t upload` |
| 上 C 板 | `pio run -e cboard_upper -t upload` |

不指定 `-e` 时默认选择下板。当前下载器协议为 CMSIS-DAP。UART1 状态端口为 115200、8-N-1，串口设备名按系统实际枚举结果选择。[构建配置](RM2027_CBorad/platformio.ini)

使用 STM32CubeIDE 时，导入 `RM2027_CBorad` 工程，选择 Debug 或 Release，并通过 [Board_Config.h](RM2027_CBorad/Core/Inc/Board_Config.h) 选择上下板角色。常规固件可以脱离 `Test/` 构建；待验证机构只在显式选择测试配置时接入。

### 当前优先测试：云台限位读取

仅在上板运行折叠与俯仰的位置观察。两台电机保持失能，分别查询 PMAX，并记录手动移动的最小、最大展开位置。

```bash
pio run -c Test/Gimbal_Test/platformio.ini -e cboard_upper
pio run -c Test/Gimbal_Test/platformio.ini -e cboard_upper -t upload
```

当串口仅接下板时，上下板均需使用该限位测试配置烧录，按链接中的步骤通过 CAN1 回传。观察下板 UART1 的 `FOLD` 和 `PITCH`，确认 `link=1 online=1 state=0 pmaxRead=1` 后，支撑好机构，缓慢手动移动，记录同一 `segment` 下的 `min_rad` 和 `max_rad`。[云台限位读取接口速查表](RM2027_CBorad/Test/Gimbal_Test/云台限位读取接口速查表.md)

Shoot 测试已另行分组，包含下板运输拨盘与上板两台摩擦轮。当前优先完成云台测量，Shoot 的测试范围和后续配置见 [Shoot 测试说明](RM2027_CBorad/Test/Shoot_Test/Shoot测试接口速查表.md)。

## DM-MC02 工程

[RM2027_MC02](RM2027_MC02/) 使用 STM32H723VGT6，当前配置经典 CAN 模式的 FDCAN1，并保留四台 M3508 的全向底盘闭环框架。C 板上的新应用分层和双板协议尚未迁入此工程。

使用 STM32CubeIDE 单独导入。接车前需要在 [main.c](RM2027_MC02/Core/Src/main.c) 填写轮半径、轮心距离、减速比、转速上限、PI、方向和限流。当前轮半径等参数为零，启动代码会跳过底盘初始化。[底盘接口](RM2027_MC02/Core/Inc/omni_chassis.h)

## 接下来需要的实测数据

- 折叠轴与俯仰轴的实物地址、PMAX、方向、有效行程及到位容差。
- 上板两台摩擦轮的正反转方向、目标转速和速度环参数。
- 拨盘送出一球对应的角度或编码器行程，以及 4 球动作的停止条件。
- 双板 CAN1 链路、掉线归零，以及合并后的输入分配和停车行为。

最新结果记录在[当前工程进度](RM2027_CBorad/当前工程进度情况.md)和[工程问题记录](RM2027_CBorad/工程问题记录.md)。

## 许可

项目采用 [Apache License 2.0](LICENSE)。STM32 HAL、CMSIS 等第三方组件保留其各自的许可声明。
