# PID 调用指南

函数、配置字段、运行状态和启用情况见 [PID 接口速查表](PID接口速查表.md)。

## 文件与当前状态

本目录位于 `/home/czy/D:/RM2027_Foot_Soldier/RM2027_CBorad/PID`，提供标准 C 的位置式 PID。每个被控对象建立独立的 `PID_HandleTypeDef`，分别保存配置、积分、滤波和误差历史。

VOFA+ 的 14 通道 JustFloat 波形发送已接入 C 板主循环，默认观察右前轮 ID1。连接方法、通道表和调参步骤见 [VOFA+ 波形观察与 PID 调参指南](VOFA+波形观察与PID调参指南.md)。

2026 年 12 月 9 日已加入六类可配置优化，以及后续功率控制使用的外部输出反馈接口。PlatformIO 和 CubeIDE 均已配置本目录的源文件及头文件路径。

| 优化方向 | 配置方式 | 当前底盘默认状态 |
| --- | --- | --- |
| 滤波 | 反馈、微分、输出分别设置时间常数 | 时间常数均为零，直通 |
| 变速积分 | 设置完整积分及停止积分的误差阈值 | 关闭 |
| 积分分离 | 设置阈值，并选择冻结或清零 | 关闭 |
| 微分先行 | DerivativeOnMeasurement | 关闭，Kd=0 |
| 前馈 | FeedforwardEnabled，逐周期传入前馈 | 关闭 |
| 抗饱和 | 条件积分、回算或仅积分限幅 | 条件积分 |
| 外部限流反馈 | BackCalculationGain，计算后回传最终给定 | 接口可用，回算增益为零 |

底盘当前从第一周期直接运行 PI，Kp=8、Ki=10、Kd=0，每轮输出限幅 ±10000，积分项限幅 ±3000。新增选项采用全零默认值，便于逐项调参。此前实物条件为悬空、尚未安装云台，新增参数的实际效果需上板确认。

## 调用关系

```text
键盘 / 遥控器 → 运动解算 → 四轮目标转子 rpm
    ↓
Chassis_SpeedControl_Update()，每轮一个独立句柄
    ↓
反馈滤波 → P / 积分优化 / D → 前馈叠加
    ↓
内部抗饱和、输出滤波及限幅
    ↓
后续功率模块分配最终电流 → CAN 发送
    ↓
成功提交后将最终指令交给 PID_ApplyOutputFeedback()
```

`Chassis_Control` 处理目标死区、换向和停止状态。通用 PID 计算误差对应的控制输出。功率分配在上述流程中留出了接口位置，当前尚未实现功率模块。

## 基本配置

`PID_StructInit()` 将 Kp、Ki、Kd 设为零，将 OutputLimit、IntegralLimit 设为 1。Optimization 全零时保持原来的矩形积分、误差微分和条件积分抗饱和。

| 成员 | 含义 | 条件 |
| --- | --- | --- |
| Kp | 每单位误差对应的比例输出 | 非负有限数 |
| Ki | 每单位误差每秒累积的积分输出 | 非负有限数 |
| Kd | 每单位误差变化率对应的微分输出 | 非负有限数 |
| OutputLimit | 最终输出绝对值上限 | 有限数且大于零 |
| IntegralLimit | 积分输出绝对值上限 | 0 至 OutputLimit |
| Optimization | PID_OptimizationTypeDef 优化参数 | 见下表 |

当前输入使用减速器前的转子 rpm，输出使用 C620 电流原始给定。Kp 单位为给定/rpm，Ki 为给定/(rpm·s)，Kd 为给定·s/rpm。其他用途可使用不同输入输出单位，但目标与反馈必须保持一致。

## 优化参数

| Optimization 成员 | 单位和用法 |
| --- | --- |
| FeedbackFilterTimeS | 反馈低通时间常数，秒，零直通 |
| DerivativeFilterTimeS | 微分低通时间常数，秒，零直通 |
| OutputFilterTimeS | 输出低通时间常数，秒，零直通 |
| VariableIntegralLow | 完整积分误差绝对值上限，和输入同单位 |
| VariableIntegralHigh | 停止积分误差绝对值下限，零关闭，启用时必须大于 Low |
| IntegralSeparationThreshold | 积分分离误差阈值，零关闭 |
| SeparationMode | PID_INTEGRAL_SEPARATION_FREEZE 冻结，PID_INTEGRAL_SEPARATION_CLEAR 清零 |
| DerivativeOnMeasurement | true 使用反馈负微分，false 使用误差微分 |
| FeedforwardEnabled | true 时将外部前馈加入总输出 |
| AntiWindup | PID_ANTI_WINDUP_CONDITIONAL、PID_ANTI_WINDUP_NONE 或 PID_ANTI_WINDUP_BACK_CALCULATION |
| BackCalculationGain | 回算增益，单位 1/s，外部输出反馈也使用此参数 |

所有浮点配置均需有限且非负。回算式内部抗饱和要求 BackCalculationGain 大于零。外部输出反馈可与条件积分配合，需配置正的 BackCalculationGain 才会修正积分。

### 滤波

三类滤波均使用实际采样时间计算一阶低通权重。

```text
alpha = elapsedS / (timeConstantS + elapsedS)
filtered = alpha × input + (1 - alpha) × previous
```

第一次反馈采样直接初始化为当前反馈。首次微分为零。输出滤波从复位后的零输出开始。复位会同时清除三类历史。

### 变速积分

误差绝对值不超过 Low 时，积分增量权重为 1。位于 Low 与 High 之间时线性减小，达到或超过 High 时为 0。

```text
积分增量 = Ki × error × elapsedS × weight
```

该实现对正负误差使用相同区间。积分消退速度也会受到变速权重影响。

### 积分分离

误差绝对值达到或超过阈值时停止误差积分。FREEZE 保留已有积分，CLEAR 清除已有积分。

冻结模式仍允许抗饱和回算修正已有积分。清零模式在分离期间维持零积分，内部回算和外部输出反馈均遵守此约定。变速积分与积分分离同时启用时，先判断分离条件。

### 微分先行

```text
误差微分 D = Kd × (error - previousError) / elapsedS
微分先行 D = -Kd × (filteredFeedback - previousFeedback) / elapsedS
```

选择微分先行后，目标阶跃不会直接进入 D 项。微分计算后可以继续进行微分低通滤波。首次计算和复位后的第一次计算将 D 项设为零。Kd=0 时 D 项输出为零。

### 前馈

前馈按周期由调用者传入，使用与最终输出一致的单位。PID_Calculate() 相当于传入零前馈，使用 PID_CalculateWithFeedforward() 可提供非零前馈。

```text
总请求 = P + I + D + feedforward
```

FeedforwardEnabled 开启后参与叠加。前馈与其他项一起接受滤波、限幅和抗饱和处理。前馈函数或物理模型由应用根据实际设备建立。

### 内部抗饱和

CONDITIONAL 以包含前馈的总请求判断饱和。超过正上限且误差为正，或低于负上限且误差为负时，停止本周期积分增长。

BACK_CALCULATION 先计算实际输出，再按差值修正积分，修正值用于下一周期。

```text
积分修正 = min(BackCalculationGain × elapsedS, 1) × (本次输出 - 总请求)
```

启用输出滤波时，滤波引起的输出差也包含在回算中。NONE 继续执行积分硬限幅和最终输出限幅。

回算修正用于 Ki>0 的实例。Ki=0 时仍可通过显式调用 PID_TrackOutput() 预置积分。

## 函数接口

```c
void PID_StructInit(PID_InitTypeDef *init);
bool PID_Init(PID_HandleTypeDef *handle, const PID_InitTypeDef *init);
void PID_Reset(PID_HandleTypeDef *handle);
float PID_Calculate(PID_HandleTypeDef *handle, float target,
                    float feedback, float elapsedS);
float PID_CalculateWithFeedforward(PID_HandleTypeDef *handle, float target,
                                   float feedback, float feedforward, float elapsedS);
bool PID_ApplyOutputFeedback(PID_HandleTypeDef *handle, float appliedOutput, float elapsedS);
void PID_TrackOutput(PID_HandleTypeDef *handle, float target,
                     float feedback, float output);
```

PID_Init() 校验配置并清除状态，失败时返回 false 且原句柄保持原值。计算函数必须在初始化成功后使用，elapsedS 必须是正的秒数，10 ms 对应 0.010f。

输入或中间计算出现非有限值时复位并返回零。PID_Reset() 保留配置并清除运行状态，应用停车时还需实际发送零给定。

## 四轮独立实例示例

```c
#include "PID.h"

static PID_HandleTypeDef wheelPID[4];

bool WheelPID_Init(void)
{
  PID_InitTypeDef PID_InitStructure;
  PID_StructInit(&PID_InitStructure);
  PID_InitStructure.Kp = 8.0f;
  PID_InitStructure.Ki = 10.0f;
  PID_InitStructure.Kd = 0.0f;
  PID_InitStructure.OutputLimit = 10000.0f;
  PID_InitStructure.IntegralLimit = 3000.0f;

  for (unsigned i = 0U; i < 4U; i++)
  {
    if (!PID_Init(&wheelPID[i], &PID_InitStructure))
    {
      return false;
    }
  }
  return true;
}

void WheelPID_Update(const float targetRPM[4], const float feedbackRPM[4],
                     float elapsedS, float current[4])
{
  for (unsigned i = 0U; i < 4U; i++)
  {
    current[i] = PID_Calculate(&wheelPID[i], targetRPM[i], feedbackRPM[i], elapsedS);
  }
}
```

### 逐项配置示例

下面为配置字段的填写示例，数值用于展示接口。需要按轮速响应调整，当前底盘默认未启用这些新增选项。

```c
PID_InitTypeDef PID_InitStructure;
PID_StructInit(&PID_InitStructure);
PID_InitStructure.Kp = 8.0f;
PID_InitStructure.Ki = 10.0f;
PID_InitStructure.Kd = 0.0f;
PID_InitStructure.OutputLimit = 10000.0f;
PID_InitStructure.IntegralLimit = 3000.0f;

/* 示例反馈滤波时间常数 10 ms。 */
PID_InitStructure.Optimization.FeedbackFilterTimeS = 0.010f;

/* 示例误差在 50 rpm 内完整积分，达到 200 rpm 停止积分。 */
PID_InitStructure.Optimization.VariableIntegralLow = 50.0f;
PID_InitStructure.Optimization.VariableIntegralHigh = 200.0f;

/* 示例 300 rpm 开始冻结积分。 */
PID_InitStructure.Optimization.IntegralSeparationThreshold = 300.0f;
PID_InitStructure.Optimization.SeparationMode = PID_INTEGRAL_SEPARATION_FREEZE;

/* 需要 D 项时再配置 Kd，微分滤波示例时间常数为 10 ms。 */
PID_InitStructure.Optimization.DerivativeOnMeasurement = true;
PID_InitStructure.Optimization.DerivativeFilterTimeS = 0.010f;

/* 前馈随计算调用传入，单位为 C620 原始给定。 */
PID_InitStructure.Optimization.FeedforwardEnabled = true;

/* 示例内部抗饱和采用条件积分，外部限流使用 5/s 回算增益。 */
PID_InitStructure.Optimization.AntiWindup = PID_ANTI_WINDUP_CONDITIONAL;
PID_InitStructure.Optimization.BackCalculationGain = 5.0f;
```

当前底盘的初始化结构体同样有 Optimization 成员。在 `Chassis_SpeedControl_StructInit()` 中配置后，会逐轮传给通用 PID。

## 功率控制接入约定

调用顺序为每轮计算电流请求、四轮集中分配功率、提交最终电流帧，然后把最终给定反馈给各轮 PID。

| 数据 | 含义 |
| --- | --- |
| Output | PID 本周期返回的请求输出，保持为请求值 |
| AppliedOutput | 外部模块回传的最终给定 |
| UnconstrainedOutput | 本周期计算的 P、I、D、前馈总请求 |
| OutputFeedbackPending | 本次计算是否仍允许接收一次最终输出反馈 |

PID_ApplyOutputFeedback() 使用 appliedOutput 与 Output 的差值修正积分，修正量用于下一周期。内部回算已处理的输出差不会被重复叠加。反馈值应为最终下发指令，通常取功率分配及整数化后的电流给定，和 PID 输出使用同一单位。

每次成功计算后至下一次计算前最多处理一次反馈。无效输入、超出 OutputLimit 的外部值或重复反馈返回 false。复位、目标死区清零后不可反馈。调用者应传入同一个控制周期的时间，不回传电流测量值。

BackCalculationGain=0 时，可记录 AppliedOutput，积分不做外部回算。成功提交 CAN 邮箱只能说明指令已提交，实际反馈仍需结合 CAN 发送结果和电调状态判断。发送失败时当前底盘进入停车并复位 PID。

底盘提供对应接口。

```c
float Chassis_SpeedControl_UpdateWithFeedforward(Chassis_SpeedControl_HandleTypeDef *handle,
                                                float targetRPM, float measuredRPM,
                                                float feedforward, float elapsedS);
bool Chassis_SpeedControl_ApplyOutputFeedback(Chassis_SpeedControl_HandleTypeDef *handle,
                                            float appliedCurrent, float elapsedS);
```

通用 PID_TrackOutput() 用于手动输出转入自动控制时预置积分，按实际给定减比例项反推，并同步反馈及微分历史。功率限制正常运行时使用 ApplyOutputFeedback 接口。

## 当前默认值与后续调参

当前默认值位于 `Chassis_SpeedControl_StructInit()`，Kp=8、Ki=10、Kd=0、CurrentLimit=10000、IntegralLimit=3000，优化参数为零，内部抗饱和为条件积分。

依次记录目标转速、反馈转速、电流请求及最终给定，每次启用一项观察。正的 BackCalculationGain 和各阈值、时间常数需结合实测确定。新增选项的软件检查不代表实际整车动态已经验证。

## 参考资料

- 湖南大学跃鹿战队的变速积分、微分先行、滤波和积分处理。[controller.c](/home/czy/E:/basic_framework/modules/algorithm/controller.c)
- USTC-RoboWalker 的积分分离、变速积分和前馈接口。[alg_pid.cpp](/home/czy/E:/robowalker_train/02_electrical_plus/02_damiao_mc02/03_usb_cdc/test_mc02_bsp/User_File/1_Middleware/Algorithm/PID/alg_pid.cpp)
- 吉林大学 TARS_Go 的自定义前馈与串级 PID。[pid.cpp](/home/czy/E:/UIML/tools/controller/pid.cpp)
- 本次实现按标准 C、实际采样时间和当前四轮接口组织，参数命名与参考库分别核对。详细方法与署名见 [PID优化方法与战队源码参考.md](../Extern/Classic/PID优化方法与战队源码参考.md)。
- 通用接口。[PID.h](PID.h)
- 通用实现。[PID.c](PID.c)
- 底盘接入。[Chassis_SpeedControl.c](../Extern/Classic/Chassis_SpeedControl.c)
- 网页使用。[键控网页使用指南.md](../Test/Classic_test/键控网页使用指南.md)
