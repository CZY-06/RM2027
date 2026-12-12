# PID 优化方法与战队源码参考

本文整理用户提供的本地战队资料，编写日期为 2026 年 12 月 8 日。用于理解算法、对照源码和后续移植。

本文代码块均为对应本地源码的摘录，部分只展示函数内部相关语句。阅读时结合原文件的结构体、初始化、调用周期和历史状态更新逻辑。

当前 C 板工程位于 `/home/czy/D:/RM2027/RM2027_CBorad`，通用算法位于 `PID/PID.c`，底盘目标与状态处理位于 `Extern/Classic/Chassis_SpeedControl.c`。

2026 年 12 月 9 日已提取通用 PID，底盘驾驶采用直接 PI 启动，Kp=8、Ki=10、Kd=0，电流限幅 ±10000，积分项限幅 ±3000。六类 PID 优化已作为可配置选项加入，当前保留默认直接 PI 与条件积分，新增滤波、变速积分、分离、前馈等默认关闭。下面的本工程摘录已同步到当前实现。调用方式见 [PID 调用指南](../../PID/README.md)。

## 来源与战队署名

| 参考仓库 | 可核实的署名或资料归属 | 本文引用内容 |
| --- | --- | --- |
| basic_framework | README 标明湖南大学 RoboMaster 跃鹿战队。controller.c 署名 wanghongxi、neozng | 梯形积分、变速积分、抗饱和、微分先行、滤波、堵转检测 |
| rm2026-hero | 用户去年的 Hero 项目，所用 controller.c 保留 HNU YueLu EC 署名 | 优化开关在实际底盘配置中的使用 |
| RM2027_YZ | 用户旧战队工程，PID 实现与跃鹿框架有相同实现 | PIDReset 清除控制历史 |
| robowalker_train | PID 源码署名 USTC-RoboWalker、yssickjgd | 变速积分、积分分离、微分先行、目标变化量前馈 |
| UIML | README 标明吉林大学 TARS_Go 战队 | 自定义前馈、串级 PID |
| RM2021_Hero | 所引 PID 库署名 SCUT-RobotLab Development Team、BigeYoung、M3chD09 | 误差滤波、模糊控制、旧版模糊增益调节 |
| new_infantry | 用户提供的已跑通参考项目，本文沿用仓库名标注 | 反馈滤波、目标斜坡、静止处理 |
| 当前 RM2027 C 板 | 本工程实现 | PI 条件积分、外部输出跟踪接口、重置 |

仓库归属和被复用算法库的原作者均按现有 README、文件头记录。引用旧战队文件时，保留其中能核实的算法库来源。

## 变量和单位约定

基本误差为 `error = target - feedback`。

| 变量 | 含义 |
| --- | --- |
| Kp、Ki、Kd | 比例、积分、微分增益 |
| Pout、Iout、Dout | 各项对最终输出的贡献 |
| ITerm | 本周期准备累加到积分输出的增量 |
| dt | 两次计算之间的时间，本文涉及的显式时间积分以秒为单位 |
| MaxOut、CurrentLimit | 最终输出绝对值上限 |
| IntegralLimit | 积分输出绝对值上限，具体含义需结合对应源码 |
| Ref / Target | 目标值 |
| Measure / Now / Current | 当前反馈值，名字 Current 在部分 PID 库里表示测量值 |

当前工程输入为减速器前的转子 rpm，输出为 C620 电流原始给定。`new_infantry` 的轮速环使用 rad/s，Hero 框架部分链路使用 deg/s。移植增益前应换算输入单位，同时核对积分是否显式乘 dt、积分限幅限制的是累计误差还是积分输出。

## 方法速查

| 方法 | 主要作用 | 当前四轮速度控制器 |
| --- | --- | --- |
| 梯形积分 | 利用当前与上次误差近似积分 | 使用矩形积分 |
| 变速积分 | 按误差大小改变积分增量 | 接口可选，默认关闭 |
| 积分分离 | 大误差区间关闭积分 | 接口可选，默认关闭 |
| 积分限幅 | 限制积分项贡献 | 已接入 |
| 条件积分抗饱和 | 达到限幅后阻止同向积分累积 | 已接入 |
| 微分先行 | 用反馈变化计算 D 项 | 接口可选，默认 Kd=0 |
| 微分滤波 | 减弱微分高频噪声 | 接口可选，默认 Kd=0 |
| 输出滤波 | 平滑最终控制输出 | 接口可选，默认关闭 |
| 误差与反馈滤波 | 平滑输入控制器的信号 | 反馈滤波可选，默认关闭 |
| 目标斜坡 | 限制目标变化速率 | 尚未接入 |
| 前馈 | 根据目标或模型预先给定 | 外部前馈接口可用，默认关闭 |
| 模糊控制、模糊增益调节 | 按隶属度和规则计算输出或增益 | 尚未接入 |
| 清除历史、目标死区 | 管理停止和状态切换 | 已接入 |
| 外部输出跟踪 | 处理手动输出与 PID 的交接 | 通用接口可用，底盘采用直接 PI |

后文还包含输出限幅、实际采样时间、串级 PID 和堵转检测等配套方法。

## 1. 梯形积分

参考来源为湖南大学跃鹿战队 basic_framework。

将当前误差和上一周期误差取平均后计算积分增量。误差随时间变化时，可改善矩形积分的数值近似精度。实际是否改善运动响应，取决于采样周期、噪声和控制参数。

```c
static void f_Trapezoid_Intergral(PIDInstance *pid)
{
    // 计算梯形的面积,(上底+下底)*高/2
    pid->ITerm = pid->Ki * ((pid->Err + pid->Last_Err) / 2) * pid->dt;
}
```

源码原始摘录，参见 [controller.c](/home/czy/E:/basic_framework/modules/algorithm/controller.c:17)。

`ITerm` 是本周期增量，后续仍需执行 `Iout += ITerm`。`Last_Err` 每周期更新，初始化和恢复控制时应避免使用无关历史误差。Ki 为零时，该环节的积分输出为零。

## 2. 变速积分

参考来源为湖南大学跃鹿战队 basic_framework，也见 USTC-RoboWalker。

误差较小时完整积分，中等误差时逐渐减弱积分，误差很大时停止增加积分。这可减少大幅调速时累积的积分，在接近目标后保留消除静差的能力。

```c
static void f_Changing_Integration_Rate(PIDInstance *pid)
{
    if (pid->Err * pid->Iout > 0)
    {
        // 积分呈累积趋势
        if (abs(pid->Err) <= pid->CoefB)
            return; // Full integral
        if (abs(pid->Err) <= (pid->CoefA + pid->CoefB))
            pid->ITerm *= (pid->CoefA - abs(pid->Err) + pid->CoefB) / pid->CoefA;
        else // 最大阈值,不使用积分
            pid->ITerm = 0;
    }
}
```

源码原始摘录，参见 [controller.c](/home/czy/E:/basic_framework/modules/algorithm/controller.c:24)。

该版本用 `CoefB` 表示完整积分区间上限，用 `CoefA` 表示过渡区间宽度。过渡区间为 B 到 A+B，A 应大于零。`Err * Iout > 0` 表示误差正在推动现有积分同向累积，反向误差可以继续消退积分。

RoboWalker 使用 A、B 两个边界表达变速区间，B 需大于 A。两套库的同名 A/B 参数含义应分别核对。

## 3. 积分分离

参考来源为USTC-RoboWalker，robowalker_train。

误差超过阈值时停止积分并清除累计误差，误差较小时恢复积分。适合需要减少大幅目标变化引起的积分超调的场景。

```cpp
if (I_Separate_Threshold == 0.0f)
{
    // 没有积分分离
    Integral_Error += speed_ratio * D_T * error;
    i_out = K_I * Integral_Error;
}
else
{
    // 有积分分离
    if (abs_error < I_Separate_Threshold)
    {
        // 不在积分分离区间上
        Integral_Error += speed_ratio * D_T * error;
        i_out = K_I * Integral_Error;
    }
    else
    {
        // 在积分分离区间上
        Integral_Error = 0.0f;
        i_out = 0.0f;
    }
}
```

源码原始摘录，参见 [alg_pid.cpp](/home/czy/E:/robowalker_train/02_electrical_plus/02_damiao_mc02/03_usb_cdc/test_mc02_bsp/User_File/1_Middleware/Algorithm/PID/alg_pid.cpp:130)。

该版本阈值为零表示关闭积分分离。`Integral_Error` 保存累计误差，`i_out` 才是乘以 Ki 后的积分输出。`speed_ratio` 来自前面的变速积分计算。

清除累计误差会改变已有的稳态补偿，是否清零、冻结或回退，应由所需动态响应决定。

## 4. 积分限幅

参考来源为吉林大学 TARS_Go 战队 UIML，也见跃鹿框架与 RoboWalker。

限制积分项能够贡献的最大输出。电机长时间达不到目标时，可以限制累计补偿的规模。

```cpp
// 计算积分
integral += error * ki;
LIMIT(integral, -maxIntegral, maxIntegral); // 积分限幅
output += integral;
```

源码原始摘录，参见 [pid.cpp](/home/czy/E:/UIML/tools/controller/pid.cpp:62)。

UIML 的这段实现中，`integral` 已经是乘过 ki 的输出贡献。积分公式按调用次数累计，ki 包含其离散周期约定。当前 RM2027 则显式使用 `Ki * error * elapsedS`，两者数值不能直接照搬。

`new_infantry` 的 `Control_PidStep()` 先对 `error * dt` 的累计值限幅，再乘 ki，限幅含义也不同。

## 5. 条件积分抗饱和

参考来源为跃鹿 basic_framework 的 f_Integral_Limit 与当前 RM2027 实现。

当 P、I 等项合成后的输出已经超过电流上限，并且误差仍推动输出继续增大时，暂停本周期积分累加。误差反向时允许积分回落，减轻解除负载或换向后的过冲。

```c
/* 使用含前馈的总请求判断饱和，滤波后的较小输出不会掩盖限幅需求。 */
if (opt->AntiWindup == PID_ANTI_WINDUP_CONDITIONAL &&
    ((rawOutput > init->OutputLimit && error > 0.0f) ||
     (rawOutput < -init->OutputLimit && error < 0.0f)))
{
  integral = integralBefore;
  rawOutput = proportional + integral + derivative + appliedFeedforward;
}
```

源码原始摘录，参见 [PID.c](/home/czy/D:/RM2027/RM2027_CBorad/PID/PID.c:195)。

代码先计算候选积分和候选输出，再判断是否提交候选积分。最终输出仍需限幅。该方法已在当前四个轮位分别使用，通用 PID 的候选输出包含 P、I、D，底盘 Kd=0。

跃鹿版本在 `f_Integral_Limit()` 中也包含阻止积分继续累积的条件，其原始比较使用已有 Iout 和误差方向，具体更新顺序与当前实现有所区别。

## 6. 最终输出限幅

参考来源为湖南大学跃鹿战队 basic_framework。

约束送给执行器的最终指令范围，保证 P、I、D 或前馈叠加后仍落在配置边界内。

```c
static void f_Output_Limit(PIDInstance *pid)
{
    if (pid->Output > pid->MaxOut)
    {
        pid->Output = pid->MaxOut;
    }
    if (pid->Output < -(pid->MaxOut))
    {
        pid->Output = -(pid->MaxOut);
    }
}
```

源码原始摘录，参见 [controller.c](/home/czy/E:/basic_framework/modules/algorithm/controller.c:84)。

`MaxOut` 为正数绝对值。限幅应覆盖所有实际输出通道，串级控制器中每一环的输出单位和限幅也需分别配置。

当前电流指令在速度控制器和 CAN 发送前均按轮位限幅，默认绝对值上限 10000。

## 7. 微分先行

参考来源为湖南大学跃鹿战队 basic_framework，也见 USTC-RoboWalker。

D 项对反馈量的变化求导。当目标阶跃变化时，目标本身的跳变不会直接进入 D 项，可减弱由目标突变引起的微分冲击。

```c
static void f_Derivative_On_Measurement(PIDInstance *pid)
{
    pid->Dout = pid->Kd * (pid->Last_Measure - pid->Measure) / pid->dt;
}
```

源码原始摘录，参见 [controller.c](/home/czy/E:/basic_framework/modules/algorithm/controller.c:64)。

在 `error = target - measure` 的符号约定下，微分先行为 `-Kd * d(measure)/dt`。该代码使用 Last_Measure 减 Measure，保持这一符号。

需有有效的 dt 和上一周期反馈值。当前工程使用 PI，尚未设置 D 项。

## 8. 微分低通滤波，也称不完全微分的一种实现

参考来源为湖南大学跃鹿战队 basic_framework。

微分会放大快速变化的测量噪声。一阶低通滤波将本周期 D 输出与上一周期滤波结果加权，减弱高频抖动。

```c
static void f_Derivative_Filter(PIDInstance *pid)
{
    pid->Dout = pid->Dout * pid->dt / (pid->Derivative_LPF_RC + pid->dt) +
                pid->Last_Dout * pid->Derivative_LPF_RC / (pid->Derivative_LPF_RC + pid->dt);
}
```

源码原始摘录，参见 [controller.c](/home/czy/E:/basic_framework/modules/algorithm/controller.c:70)。

`Derivative_LPF_RC` 为滤波时间常数，单位秒。RC 增大通常会加强平滑，同时增加滞后。有效 dt 为正、RC 不小于零时，权重分别为 dt/(RC+dt) 和 RC/(RC+dt)。

使用微分先行时，可先计算反馈微分，再对 D 项滤波。

## 9. 输出低通滤波

参考来源为湖南大学跃鹿战队 basic_framework。

对 P、I、D 合成后的输出做一阶平滑，可减小最终电流指令的快速变化。

```c
static void f_Output_Filter(PIDInstance *pid)
{
    pid->Output = pid->Output * pid->dt / (pid->Output_LPF_RC + pid->dt) +
                  pid->Last_Output * pid->Output_LPF_RC / (pid->Output_LPF_RC + pid->dt);
}
```

源码原始摘录，参见 [controller.c](/home/czy/E:/basic_framework/modules/algorithm/controller.c:77)。

`Output_LPF_RC` 为输出滤波时间常数。该版本在滤波后执行最终输出限幅。输出滤波会增加控制延迟，停车时还需由控制状态管理明确清除或覆盖历史输出。

## 10. 误差滤波与转速反馈滤波

参考来源为RM2021_Hero 中署名 SCUT-RobotLab 的 PID 库，以及 new_infantry。

对进入控制器的误差或测量值进行低通处理，可降低传感噪声引起的输出抖动。误差滤波会同时影响目标变化，单独滤波反馈则主要处理测量信号。

```cpp
/* Using Low-Pass Filter to preprocess*/
Error = LowPass_error.f(Error);
```

源码原始摘录，参见 [PID.cpp](/home/czy/E:/RM2021_Hero/Chassis/SRML/Middlewares/Algorithm/PID.cpp:124)。

```c
for (index = 0U; index < CHASSIS_MOTOR_COUNT; ++index) {
    s_wheel_feedback_filtered[index] +=
        CHASSIS_SPEED_FEEDBACK_ALPHA *
        (g_wheel_motor[index].feedback.rotor_speed_rad_s -
         s_wheel_feedback_filtered[index]);
    feedback[index] = s_wheel_feedback_filtered[index];
}
```

源码原始摘录，参见 [control.c](/home/czy/E:/new_infantry/test/chassis&&feed/App/Src/control.c:137)。

`CHASSIS_SPEED_FEEDBACK_ALPHA` 是新反馈权重，更新形式为 `filtered += alpha * (measured - filtered)`。alpha 通常取 0 到 1，越小越平滑、延迟越大。

这是每次调用的固定权重，实际时间常数随调用周期变化。跨工程使用时应结合采样率重新确定。

## 11. 目标速度斜坡

参考来源为new_infantry 参考项目。

限制目标轮速每周期的变化量，使起步、调速和换向逐渐过渡，减少直接给速度环施加阶跃。

```c
/* 目标再做斜坡，避免使能/换向瞬间给速度环一个阶跃。 */
for (index = 0U; index < CHASSIS_MOTOR_COUNT; ++index) {
    float delta = target[index] - s_wheel_target_ramped[index];
    float max_delta = CHASSIS_TARGET_SLEW_RAD_S2 * dt;

    s_wheel_target_ramped[index] +=
        Chassis_ClampFloat(delta, -max_delta, max_delta);
    target[index] = s_wheel_target_ramped[index];
}
```

源码原始摘录，参见 [control.c](/home/czy/E:/new_infantry/test/chassis&&feed/App/Src/control.c:238)。

`CHASSIS_TARGET_SLEW_RAD_S2` 是转子目标角加速度限值，单位 rad/s²，乘 dt 后得到本周期允许变化量。该参数数值越大，斜坡限制越弱。

当前工程目标使用 rpm，后续接入时加速度参数需相应换算为 rpm/s。

## 12. 目标变化量前馈

参考来源为USTC-RoboWalker，robowalker_train。

在目标变化时额外给出一部分控制量，使执行器更早响应调速请求。该版本采用相邻周期目标差分。

```cpp
// 计算前馈

f_out = K_F * (Target - Pre_Target);

// 计算输出

Out = p_out + i_out + d_out + f_out;
```

源码原始摘录，参见 [alg_pid.cpp](/home/czy/E:/robowalker_train/02_electrical_plus/02_damiao_mc02/03_usb_cdc/test_mc02_bsp/User_File/1_Middleware/Algorithm/PID/alg_pid.cpp:166)。

原式为 `K_F * (Target - Pre_Target)`，没有除以 D_T。目标恒定后这部分输出归零，K_F 的数值与其调用周期约定相关。

若希望根据物理加速度给定，需要明确目标差分与 dt 的关系，再根据模型或实测确定前馈系数。

## 13. 自定义模型前馈

参考来源为吉林大学 TARS_Go 战队 UIML。

通过函数按目标计算额外给定，可以表达速度相关阻力或其他已知扰动的补偿。反馈 PID 继续修正模型误差。

```cpp
// 加入前馈
output += feedforward(reference);
// 输出限幅
LIMIT(output, -maxOutput, maxOutput);
```

源码原始摘录，参见 [pid.cpp](/home/czy/E:/UIML/tools/controller/pid.cpp:108)。

所在函数为 `PID::FeedforwardCalc(reference, feedback, feedforward)`，参数 feedforward 为返回 float 的可调用对象。这里前馈与 PID 输出相加后统一限幅。

具体函数、系数和单位需要由模型或实测确定。当前底盘直接使用 PI，后续可结合稳态数据进一步建立前馈模型。

## 14. 模糊规则直接输出控制量

参考来源为RM2021_Hero 中的 SCUT-RobotLab PID 库。

按误差和误差变化率分别计算隶属度，将规则表输出加权平均，可构造分区、非线性的控制特性。

```cpp
float FuzzyPID::Adjust()
{
  if (UpdataTimeStamp())
    return 0;

  Error = Target - Current;
  float d_err = (Error - pre_error) / dt;
  pre_error = Error;
  d_err = LowPass_d_err.f(d_err);

  Out = 0;
  float ms_sum = 0;
  for (int i = 0; i < 3; i++)
  {
    for (int j = 0; j < 3; j++)
    {
      float ms_error = Membership(Error, error_N, error_P, i);
      float ms_d_err = Membership(d_err, d_err_N, d_err_P, j);
      float ms = ms_error * ms_d_err;
      ms_sum += ms;
      Out += ms * Table[i][j];
    }
  }
  Out /= ms_sum;
  return Out;
}
```

源码原始摘录，参见 [PID.cpp](/home/czy/E:/RM2021_Hero/Chassis/SRML/Middlewares/Algorithm/PID.cpp:175)。

`Membership()` 计算隶属度，`Table[i][j]` 保存规则输出，`ms_sum` 为权重总和。这个函数直接根据规则表生成输出。

移植时需检查隶属函数覆盖范围、dt、权重和是否为零，并为最终输出配置限幅。这里的摘录本身没有对 `ms_sum` 做零值检查。本文尚未确认该 FuzzyPID 在机器人应用层被启用。

## 15. 模糊增益调节

参考来源为RM2021_Hero 的旧版 old_PID.cpp。

根据误差对应的隶属度，对各区域的 kp、ki、kd 加权，随后更新 PID 参数，实现随工作区间变化的增益。

```cpp
kp = (Ux_NS * this->NS_kp + Ux_PS * this->PS_kp +Ux_NM * this->NM_kp + Ux_PM * this->PM_kp + Ux_NB * this->NB_kp + Ux_PB * this->PB_kp)/(Ux_NS + Ux_PS + Ux_NM + Ux_PM + Ux_NB + Ux_PB);
ki = (Ux_NS * this->NS_ki + Ux_PS * this->PS_ki +Ux_NM * this->NM_ki + Ux_PM * this->PM_ki + Ux_NB * this->NB_ki + Ux_PB * this->PB_ki)/(Ux_NS + Ux_PS + Ux_NM + Ux_PM + Ux_NB + Ux_PB);
kd = (Ux_NS * this->NS_kd + Ux_PS * this->PS_kd +Ux_NM * this->NM_kd + Ux_PM * this->PM_kd + Ux_NB * this->NB_kd + Ux_PB * this->PB_kd)/(Ux_NS + Ux_PS + Ux_NM + Ux_PM + Ux_NB + Ux_PB);

SetPIDPara(kp,ki,kd);
```

源码原始摘录，参见 [old_PID.cpp](/home/czy/E:/RM2021_Hero/Chassis/SRML/Middlewares/Algorithm/old_PID.cpp:340)。

代码位于 `FUZZYPID::Defuzzification()`，后续由 `AdjustPID()` 计算 P、I、D。原函数还接收 errorC，但这里的三组增益加权式使用的是由 error 生成的隶属度。

各区间增益、隶属函数和权重分母都需要核查。仅有该函数的源码，还不能证明本底盘适用或其在线调参已得到实车验证。

## 16. 清除积分、误差与滤波历史

参考来源为用户旧战队 RM2027_YZ 的 PIDReset，也见当前 RM2027。

停车、断联和控制状态切换时复位控制历史，避免重新使能时沿用上一次动作留下的积分和微分状态。

```c
void PIDReset(PIDInstance *pid)
{
    if (pid == NULL) {
        return;
    }

    pid->Measure = 0.0f;
    pid->Last_Measure = 0.0f;
    pid->Err = 0.0f;
    pid->Last_Err = 0.0f;
    pid->Last_ITerm = 0.0f;
    pid->Pout = 0.0f;
    pid->Iout = 0.0f;
    pid->Dout = 0.0f;
    pid->ITerm = 0.0f;
    pid->Output = 0.0f;
    pid->Last_Output = 0.0f;
    pid->Last_Dout = 0.0f;
    pid->Ref = 0.0f;
    pid->DWT_CNT = 0U;
    pid->dt = 0.0f;
    pid->ERRORHandler.ERRORCount = 0U;
    pid->ERRORHandler.ERRORType = PID_ERROR_NONE;
    (void)DWT_GetDeltaT(&pid->DWT_CNT);
}
```

源码原始摘录，参见 [controller.c](/home/czy/E:/RM2027_YZ/c-board/components/algorithms/pid/controller.c:136)。

该函数保留配置字段，清除历史状态并重置计时。当前工程每个轮位的 `Chassis_SpeedControl_Reset()` 会清除 PID 历史和上次目标，已在停止、反馈失效和控制来源切换路径调用。

## 17. 目标死区与静止输出处理

参考来源为当前 RM2027 实现，以及 new_infantry 的静止清零处理。

当轮位目标接近零时归零输出并清除历史，可避免无运动请求时残留积分继续驱动电机。

```c
if (!isfinite(targetRPM) || !isfinite(measuredRPM) || !isfinite(feedforward) ||
    !isfinite(elapsedS) || elapsedS <= 0.0f ||
    fabsf(targetRPM) <= init->TargetDeadbandRPM)
{
  Chassis_SpeedControl_Reset(handle);
  return 0.0f;
}
```

源码原始摘录，参见 [Chassis_SpeedControl.c](/home/czy/D:/RM2027/RM2027_CBorad/Extern/Classic/Chassis_SpeedControl.c:98)。

当前 `TargetDeadbandRPM` 默认 1 rpm，对目标转速取绝对值判断。此路径在目标落入死区时释放该轮输出。需要主动零速保持的用途应另行定义控制策略。

new_infantry 的部分静止清零逻辑同时检查无输入和实际转速接近静止。它与单纯按误差死区关闭输出的行为不同，阅读源码时应核对触发条件。

## 18. 实际采样间隔积分

参考来源为湖南大学跃鹿战队 basic_framework，以及当前 RM2027。

积分乘以实际经过的时间，微分除以实际时间，可让系数单位在不同调用间隔下更明确。固定周期实现则需要保证定时和参数约定一致。

```c
pid->dt = DWT_GetDeltaT(&pid->DWT_CNT); // 获取两次pid计算的时间间隔,用于积分和微分
```

同一函数在误差超出死区时执行以下计算。

```c
pid->Pout = pid->Kp * pid->Err;
pid->ITerm = pid->Ki * pid->Err * pid->dt;
pid->Dout = pid->Kd * (pid->Err - pid->Last_Err) / pid->dt;
```

源码原始摘录，参见 [controller.c](/home/czy/E:/basic_framework/modules/algorithm/controller.c:153)。

跃鹿代码通过 DWT 记录相邻计算的 dt。当前底盘使用 HAL tick 计算实际 elapsed，再转换为秒传给控制器。

微分要求 dt 为正。控制间隔过长时，当前应用层会进入停车路径并清除控制状态。

## 19. 串级 PID

参考来源为吉林大学 TARS_Go 战队 UIML。

外环的输出作为内环目标。例如角度环产生速度目标，再由速度环产生执行器指令，可用于位置或角度跟踪。

```cpp
float CascadePID::CascadeCalc(float angleRef, float angleFdb, float speedFdb)
{
    outer.SingleCalc(angleRef, angleFdb);     // 计算外环(角度环)
    inner.SingleCalc(outer.output, speedFdb); // 计算内环(速度环)
    output = inner.output;

    return output;
}
```

源码原始摘录，参见 [pid.cpp](/home/czy/E:/UIML/tools/controller/pid.cpp:148)。

这里 outer 是角度环，inner 是速度环。两个环分别维护参数和历史，外环输出限幅使用速度单位，内环输出限幅使用执行器指令单位。

当前四轮运动请求直接进入速度闭环。电流给定由 C620 接收并执行电流调节，当前上位机每轮控制器反馈量为转子速度。

## 20. 堵转状态检测

参考来源为湖南大学跃鹿战队 basic_framework。

在目标非零、输出有效时统计较大的相对跟踪误差，超过计数阈值后标记可能堵转。属于控制运行状态检测。

```c
static void f_PID_ErrorHandle(PIDInstance *pid)
{
    /*Motor Blocked Handle*/
    if (fabsf(pid->Output) < pid->MaxOut * 0.001f || fabsf(pid->Ref) < 0.0001f)
        return;

    if ((fabsf(pid->Ref - pid->Measure) / fabsf(pid->Ref)) > 0.95f)
    {
        // Motor blocked counting
        pid->ERRORHandler.ERRORCount++;
    }
    else
    {
        pid->ERRORHandler.ERRORCount = 0;
    }

    if (pid->ERRORHandler.ERRORCount > 500)
    {
        // Motor blocked over 1000times
        pid->ERRORHandler.ERRORType = PID_MOTOR_BLOCKED_ERROR;
    }
}
```

源码原始摘录，参见 [controller.c](/home/czy/E:/basic_framework/modules/algorithm/controller.c:97)。

原实现阈值为相对误差 0.95，计数超过 500 后设置错误类型。原注释中出现 1000，与实际比较值不同，应以代码为准。计数对应的时间取决于调用周期。

该函数只设置错误标志，后续停车或故障恢复需由应用处理。此检测在尚未起转、刚调速时也可能累计，移植时需结合启动阶段和实际工况定义允许误差及持续时间。

## 21. 外部输出跟踪与 PID 衔接

参考来源为当前 RM2027 的通用 PID 模块。此前底盘采用过固定给定起转辅助，现已切换为从第一周期直接 PI 调节。通用输出跟踪接口保留供其他手动给定交接场景使用，功率限制接入 PID_ApplyOutputFeedback() 处理最终指令回算。

外部控制期间，根据当前给定反推积分项，可减少交接时因积分为零造成的突变。

```c
void PID_TrackOutput(PID_HandleTypeDef *handle, float target,
                     float feedback, float output)
{
  if (handle == NULL)
  {
    return;
  }
  float error = target - feedback;
  float proportional = handle->Init.Kp * error;
  if (!isfinite(target) || !isfinite(feedback) || !isfinite(output) ||
      !isfinite(error) || !isfinite(proportional))
  {
    PID_Reset(handle);
    return;
  }
  PID_Reset(handle);
  handle->Error = error;
  handle->Proportional = proportional;
  handle->Output = Limit(output, handle->Init.OutputLimit);
  handle->Integral = Limit(handle->Output - proportional, handle->Init.IntegralLimit);
  handle->UnconstrainedOutput = proportional + handle->Integral;
  handle->AppliedOutput = handle->Output;
  handle->FilteredFeedback = feedback;
  handle->PreviousFeedback = feedback;
  handle->PreviousError = error;
  handle->HasHistory = true;
}
```

源码原始摘录，参见 [PID.c](/home/czy/D:/RM2027/RM2027_CBorad/PID/PID.c:275)。

积分跟踪式为 `Integral = limit(output - proportional)`，其衔接效果受积分限幅和反馈变化影响。当前底盘驾驶采用 `PID_Calculate()`，此接口供需要外部给定的应用调用。

截至本文记录，底盘悬空、尚未安装云台。右前轮曾在固定给定 700 时确认能自行起转。目前默认 Kp=8、Ki=10、Kd=0，输出限幅 ±10000，积分项限幅 ±3000，直接闭环的动态响应需重新确认。

## 优化功能的实际启用

算法库中定义了功能，还需在初始化时启用，相关增益和参数也要有效。下面为用户去年 Hero 底盘速度环的实际配置。

```c
.speed_PID = {
    .Kp = 4.0f,
    .Ki = 0.04f,
    .Kd = 0.0f,
    .IntegralLimit = 1000.0f,
    .Improve = PID_Trapezoid_Intergral | PID_Integral_Limit | PID_Derivative_On_Measurement,
    .MaxOut = 10000.0f,
},
```

源码原始摘录，参见 [main.c](/home/czy/E:/rm2026-hero/test/hero/integrated_demo/main.c:238)。

这里启用了梯形积分、积分限幅和微分先行。Ki=0.04 会产生积分作用，Kd=0 使 D 项输出为零。代码中的增益和限幅需要结合 Hero 的单位及串级控制链理解。

basic_framework 头文件还定义了 `PID_Proportional_On_Measurement` 枚举，但所检索的 controller.c 中没有相应计算分支，因此本文没有将其列为已实现方法。

## 当前工程已接入的参数

| 参数 | 当前值 | 单位或含义 |
| --- | --- | --- |
| Kp | 8.0 | 电流原始单位 / rpm |
| Ki | 10.0 | 电流原始单位 / (rpm × s) |
| CurrentLimit | 10000 | 每轮输出绝对值上限 |
| IntegralLimit | 3000 | 每轮积分输出绝对值上限 |
| TargetDeadbandRPM | 1 | 目标转速死区，rpm |

每个轮子独立保存 PID 积分和误差历史。PI 参数可按轮位初始化，后续需结合悬空、落地及安装云台后的实际响应记录调整。

## 原始资料入口

以下链接指向当前电脑上的参考资料，工程复制到其他电脑时需要连同参考仓库或更新链接。

- 湖南大学跃鹿战队的框架署名与介绍。[basic_framework README](/home/czy/E:/basic_framework/README.md)
- 跃鹿框架的 PID 优化实现。[controller.c](/home/czy/E:/basic_framework/modules/algorithm/controller.c)
- 跃鹿框架的参数整定说明，包含前馈与模型控制讨论。[合理地进行PID参数整定.md](/home/czy/E:/basic_framework/.Doc/合理地进行PID参数整定.md)
- 用户去年 Hero 的电机与控制配置。[main.c](/home/czy/E:/rm2026-hero/test/hero/integrated_demo/main.c)
- 用户旧战队的 PID 实现。[controller.c](/home/czy/E:/RM2027_YZ/c-board/components/algorithms/pid/controller.c)
- USTC-RoboWalker 的 PID 算法。[alg_pid.cpp](/home/czy/E:/robowalker_train/02_electrical_plus/02_damiao_mc02/03_usb_cdc/test_mc02_bsp/User_File/1_Middleware/Algorithm/PID/alg_pid.cpp)
- 吉林大学 TARS_Go 的项目署名与介绍。[UIML README](/home/czy/E:/UIML/README.md)
- UIML 前馈与串级控制。[pid.cpp](/home/czy/E:/UIML/tools/controller/pid.cpp)
- RM2021_Hero 中 SCUT-RobotLab PID 库。[PID.cpp](/home/czy/E:/RM2021_Hero/Chassis/SRML/Middlewares/Algorithm/PID.cpp)
- RM2021_Hero 的旧版模糊增益调节。[old_PID.cpp](/home/czy/E:/RM2021_Hero/Chassis/SRML/Middlewares/Algorithm/old_PID.cpp)
- 已跑通参考项目的轮速控制链。[control.c](</home/czy/E:/new_infantry/test/chassis&&feed/App/Src/control.c>)
- 通用 PID 接口与调用指南。[README.md](../../PID/README.md)
- 本工程的速度控制器。[Chassis_SpeedControl.c](Chassis_SpeedControl.c)
