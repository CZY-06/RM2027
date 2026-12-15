# RM2027 C 板工程导航

**[烧录方式](Flashing_Methods/README.md)**　默认双 DAP 分板 SWD，沿用 `pio run -e <环境名> -t upload`。根目录直接 `platformio run --target upload` 烧录默认下板。保留一只 DAP 在下板时用 `./flash single`。

本车双 DAP 联调使用下板 cboard_heading_debug 和上板 cboard_fold_angle_upper。下板负责四轮速度、航向闭环与遥控桥接，Yaw 因同步带故障停用。上板负责颈部让位与下巴限速跟随。正式基础环境为 cboard_lower / cboard_upper。[板卡与构建配置](platformio.ini) · [当前工程进度](当前工程进度情况.md)

**按任务直达**　[改拨杆或键位](Applacation/Remote_Control/远程控制接口速查表.md) · [调用四轮底盘](Applacation/Classic/Classic接口速查表.md) · [调用云台](Applacation/Gimbal/Gimbal接口速查表.md) · [调用运输拨盘](Applacation/Shoot/Shoot接口速查表.md) · [调轮速 PI](Extern/Classic/底盘速度环接口速查表.md) · [查电机驱动](#电机驱动)

## 应用与执行

`Core/Src/main.c` 初始化外设并按板卡角色选择入口。下板由 `LowerBoard_Init()` 统一启动 CAN2，接收回调将 FIFO0 报文分给各机构。`LowerBoard_Poll()` 更新输入和控制权限，再调用三个应用。应用层公开初始化、轮询接口，执行层负责反馈、闭环和电机报文。

| 模块 | 封装职责 | 接口与实现入口 |
| --- | --- | --- |
| 下板调度 | 管理共享 CAN2 的启动顺序、反馈分发和主循环调用顺序。 | [应用总览](Applacation/README.md) · [板卡调度接口速查表](Applacation/Board/板卡调度接口速查表.md) |
| Classic 底盘 | 对外提供四轮初始化、轮询、诊断。执行层把车体速度转换成四个轮速目标，按 C620 的组帧发送电流给定。 | [Classic 接口速查表](Applacation/Classic/Classic接口速查表.md) · [四轮状态与单轮测试](Test/Classic_test/Classic_test接口速查表.md) |
| Gimbal 云台 | 按角色调用相应轴。下板 Yaw 读取达妙反馈和 MIT 量程，管理接管、使能及位置目标。上板折叠、俯仰的限位读取实现在 `Test/Gimbal_Test`。 | [Gimbal 接口速查表](Applacation/Gimbal/Gimbal接口速查表.md) · [Yaw 状态与诊断](Test/Gimbal_Test/Yaw遥控测试说明.md) · [云台限位读取](Test/Gimbal_Test/云台限位读取接口速查表.md) |
| Shoot 运输拨盘 | 封装 M2006 + C610 的输入接管、转子反馈和速度 PI，使用下板 CAN2 的 ID 5。 | [Shoot 接口速查表](Applacation/Shoot/Shoot接口速查表.md) · [运输拨盘实现](Extern/Shoot/Transport_Disc.c) |
| 公共 CAN 发送 | 各执行模块用自己的请求记录提交帧、轮询邮箱完成状态，并按需中止待发请求。 | [CAN_Tx.h](Extern/Common/CAN_Tx.h) · [CAN 过滤器说明](CAN过滤器Bank说明.md) |

串口文本状态输出统一放在工程根目录的 [Letter](Letter/README.md)。

## 输入、运动学与闭环

| 模块 | 输入与输出 | 接口速查 |
| --- | --- | --- |
| 遥控接收与解码 | USART3 的 DMA 接收交给 DT7/DR16 或 ET08/RF206S 解码，输出通道、拨杆、在线状态和计数。 | [遥控器接口速查表](RC_Control_Computation/遥控器接口速查表.md) |
| 操纵输入 | `Remote_Control_test` 每轮生成一份共用快照，统一摇杆方向、死区、归一化和档位。 | [Remote_Control_test 接口速查](RC_Control_Computation/Remote_Control_test.md) |
| 远程控制仲裁 | `OperatingMode` 根据快照和 UART1 键盘选择控制源、联动或单测模式，并决定摇杆归属。修改 A/B/C/D 行为从这里进入。 | [远程控制接口速查表](Applacation/Remote_Control/远程控制接口速查表.md) |
| 四轮运动学 | 在车体速度与四轮输出轴角速度之间做正解、逆解。当前底盘使用全向轮；麦克纳姆轮有独立接口。 | [全向轮接口速查表](Wheel_kinematics/OmniWheel接口速查表.md) · [麦克纳姆轮接口速查表](Wheel_kinematics/MecanumWheel接口速查表.md) |
| 单轮速度控制 | 每个轮子持有独立句柄，根据目标和实测转子 rpm 计算电流给定，并接收最终输出反馈。 | [底盘速度环接口速查表](Extern/Classic/底盘速度环接口速查表.md) |
| 通用 PID | 按实例保存参数、误差和积分等状态，提供计算、复位、前馈及抗饱和接口。 | [PID 接口速查表](PID/PID接口速查表.md) · [VOFA+ 调参指南](PID/VOFA+波形观察与PID调参指南.md) |

## 电机驱动

`Motor_Drivers/` 按型号组织。配置实例时从对应的 `*_StructInit()` 和 `*_Init()` 开始，报文格式、配置字段和返回值见本型号速查表。

| 型号 | 封装范围 | 接口速查 |
| --- | --- | --- |
| M3508 + C620 | 绑定 CAN 句柄与电调 ID，计算反馈 ID、组帧 ID 和电流槽位。当前用于四个底盘轮。 | [M3508 接口速查表](Motor_Drivers/3508接口速查表.md) |
| M2006 + C610 | 绑定电调地址及组帧槽位。运输拨盘的实测转速处理与 PI 在执行层。 | [M2006 接口速查表](Motor_Drivers/2006接口速查表.md) |
| GM6020 | 建立本型号的 CAN 实例，计算命令和反馈地址。 | [GM6020 接口速查表](Motor_Drivers/GM6020接口速查表.md) |
| DM-J4310-2EC | 绑定 CAN_ID、Master ID 与模式，提供 MIT、位置速度、速度和力位混控接口。当前下板 Yaw 使用 MIT。 | [J4310 接口速查表](Motor_Drivers/DM_J4310_2EC接口速查表.md) |
| DM-J4340-2EC | 提供同类四模式接口。MIT 给定按该驱动器实际的 PMAX、VMAX、TMAX 编码。 | [J4340 接口速查表](Motor_Drivers/DM_J4340_2EC接口速查表.md) |
| ZDT X42S V2 | 按电机使用的 X 或 Emm 固件分别封装地址、使能、停止、速度、位置和同步命令。 | [X 固件接口速查表](Motor_Drivers/X-ZDT_x42S_V2接口速查表.md) · [Emm 固件接口速查表](Motor_Drivers/Emm-ZDT_x42S_V2接口速查表.md) |

[通用 IMU 库](IMU/README.md) · [底盘航向接口](Extern/Classic/底盘航向接口速查表.md) · [BMI088 诊断与航向调试](IMU/IMU航向使用说明.md)。

## 调试与验证记录

- 查看当前固件角色、联动与单测方式：[双 C 板角色说明](双C板角色编译切换说明.md)。
- 使用 UART1 键控网页或核对串口连接：[键控网页使用指南](Test/Classic_test/键控网页使用指南.md)。
- 核对哪些机构已经实车跑通、哪些仍待验证：[工程进度](当前工程进度情况.md) · [现场问题记录](工程问题记录.md)。

双板 CAN1 周期意图、心跳和超时接口见 [TWO_Borad_Connect](TWO_Borad_Connect/TWO_Borad_Connect接口速查表.md)。上板电机待测配置见 [上板电机接口速查表](Test/Upper_Board/上板电机接口速查表.md)。

底盘和云台并行的联调构建与按键见[遥控云台桥接](Test/Gimbal_Test/遥控云台桥接接口速查表.md)。颈部 PI 与下巴随动参数见 [折叠角度环测试](Test/Gimbal_Test/折叠角度环测试接口速查表.md)。
