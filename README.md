# RM2027_Foot_Soldier

RoboMaster 2027 步兵机器人嵌入式工程。两块 STM32F407 C 型开发板通过 CAN1 通信，各自通过 CAN2 控制本板电机。下板运行四轮全向底盘速度与航向闭环，上板负责折叠云台的颈部让位和下巴跟随。工程提供独立实例的 PID、IMU 模块，以及遥控、键鼠和串口诊断入口。

当前联调以双 C 板为主，仓库另含 DM-MC02（STM32H723）适配工程。实车待测项见[当前工程进度](RM2027_CBorad/当前工程进度情况.md)。

**快速入口**　[双 C 板烧录方式](RM2027_CBorad/Flashing_Methods/README.md) · [模块导航与接口速查](RM2027_CBorad/README.md) · [当前工程进度](RM2027_CBorad/当前工程进度情况.md) · [远程控制规则](RM2027_CBorad/Applacation/Remote_Control/远程控制接口速查表.md) · [云台限位读取](RM2027_CBorad/Test/Gimbal_Test/云台限位读取接口速查表.md) · [现场问题记录](RM2027_CBorad/工程问题记录.md)

## 当前进展

C 板工程已接入通用 IMU 库、下板航向闭环和上板颈部让位／下巴跟随。通用 IMU 版通过了三个相关环境的编译和主机回归，尚待本车实测。下板 Yaw 因同步带故障停用，正式 Shoot 保持拨盘零电流。[通用 IMU 接口](RM2027_CBorad/IMU/README.md)

下一轮先做下板 BMI088 只读检查，再验证遥控行驶时的航向重捕、IMU 回退和四轮 PI 带载响应。随后复测上板端点、双板 D 档切换和急停／失联。各项环境、日志字段、历史实车结论见[当前工程进度与测试顺序](RM2027_CBorad/当前工程进度情况.md)。

## 仓库结构

```text
RM2027_Foot_Soldier/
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
│   ├── IMU/                       BMI088 采样、零偏标定和相对航向估计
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
| A 上位 | 遥控模式，左杆控制底盘前后、横移；B 中、下位右杆横向转底盘，B 上位小陀螺 |
| A 下位 | 键盘鼠标模式，W/S/A/D 控制底盘平移，鼠标水平控制 Yaw |
| 右杆上下 / 鼠标垂直 | 上板确认云台实际升起后，允许产生俯仰请求 |
| B 上位 | 请求小陀螺和摩擦轮；摩擦轮须满足云台实际升起条件 |
| C 中位 | 在 B 上位、云台实际升起、摩擦轮实际就绪时，请求 1 球 |
| C 上位 | 同样前提下请求 4 球，保持档位不会重复触发 |
| D 下位 / 上位 | 请求折叠 / 升起 |
| 遥控掉线或 `!` 急停 | 撤销运动请求；`x` 解除串口急停并释放按键 |

上板联调已有折叠、升起端点和下巴跟随参数。单球行程、摩擦轮目标转速及正式就绪反馈仍需标定。上板尚未发布经过实测确认的 `Raised`、`FrictionReady`，所以对应动作保持禁止；当前正式应用让拨盘保持零电流。输入请求与实际机构到位状态分别处理。[完整规则及键鼠协议](RM2027_CBorad/Applacation/Remote_Control/远程控制接口速查表.md)

未来的 IMU 工作包括按云台朝向确定底盘前方、底盘跟随，以及自转时的云台自稳。当前使用原车体系，尚未接入这些闭环。

## 构建与烧录

### 双 DAP 与单 DAP 烧录

在 `RM2027_CBorad` 目录沿用原 PlatformIO 命令。默认下板用 `platformio run --target upload`，上板用 `pio run -e cboard_upper -t upload`。每条上传命令只针对对应板。当前联调目标及按 USB 序列号分别下载的方法见[烧录方式](RM2027_CBorad/Flashing_Methods/README.md)。

单 DAP 是可选入口 `./flash single`。已安装分区引导并希望保留它时请选单 DAP；普通裸机工程直接上传会写入 Flash 起始区。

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

- 通用 IMU 版的标定、静置漂移、行驶中航向重捕和 IMU 回退日志。
- 四轮闭环的目标与实测 RPM、电流限幅和带载温升。
- 已标定云台两端的回程、水平、机械间隙与保持温升。
- 上板两台摩擦轮的正反转方向、目标转速和速度环参数。
- 拨盘送出一球对应的角度或编码器行程，以及 4 球动作的停止条件。
- 双板 CAN1 链路、掉线归零，以及合并后的输入分配和停车行为。

最新结果记录在[当前工程进度](RM2027_CBorad/当前工程进度情况.md)和[工程问题记录](RM2027_CBorad/工程问题记录.md)。

## 许可

项目采用 [Apache License 2.0](LICENSE)。STM32 HAL、CMSIS 等第三方组件保留其各自的许可声明。
