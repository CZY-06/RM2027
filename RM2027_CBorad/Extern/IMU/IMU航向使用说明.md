# 下板 BMI088 诊断与底盘航向调试说明

下板 DAP 序列号为 507874000034。12 月 15 日交接记录中采样率约 990 Hz，俯视逆时针为正。该记录对应协作者的板上版本，本工程移植版本须另做实车复测。串口号以当次枚举为准。

## 1. 先做只读 IMU 诊断

新环境 `cboard_imu_diag` 只初始化 SPI1/BMI088 和 UART1，不启动 CAN，不发送任何电机控制帧。上板保持原有折叠固件，不需要重烧。

```bash
cd RM2027_CBorad
pio run -e cboard_imu_diag
# 仅连接下板 DAP 时烧录；用户自行安排烧录时机
pio run -e cboard_imu_diag -t upload
pio device monitor -p /dev/ttyACM1 -b 115200
```

把底盘静置约 1 秒完成零偏标定。每 200 ms 输出一行：

```text
IMU boot=1 valid=1 cal=1 state=3 accId=0x1E gyroId=0x0F err=0x0 samples=... rate_hz=1000 t_us=... dt_us=1000 jitter_us=... bias=[...] raw=[...] gyro=[...] yawRate=... heading=... accel=[...]
```

需要记录并确认：

- `accId=0x1E`、`gyroId=0x0F`，`boot=1`、`cal=1`、`valid=1`、`err=0x0`。
- `rate_hz` 接近 1000，`dt_us` 接近 1000，`jitter_us` 为实际采样抖动。
- 静止时 `gyro=[...]` 接近零，`yawRate` 接近零，`heading` 在 60 秒内的漂移量。
- 俯视底盘逆时针缓慢转动：`yawRate` 必须为正；顺时针为负。若符号相反，在下板环境 `platformio.ini` 的 `cboard_heading_debug.build_flags` 中增加 `-DRM2027_IMU_YAW_SIGN=-1.0f`（或改 `Imu_Heading.h` 默认值）。如果板卡竖轴不是 Z 轴，设置 `-DRM2027_IMU_YAW_AXIS=0` 或 `1`。
- 标定窗口 512 个样本，要求三轴峰峰值不超过 0.10 rad/s；上电时若被搬动，`calRestart` 会增加并自动重开窗口。

## 1b. 遥控底盘 + 只读 IMU 诊断（不进入闭环）

环境 `cboard_imu_rc_diag` 在 `cboard_heading_debug` 基础上增加 `-DRM2027_CHASSIS_HEADING_DIAG_ONLY=1`：保留原有遥控底盘开环控制，同时采样 IMU 并输出 `HEAD` 行，但强制 `branch=0`、不修改 `YawRadps`，适合在符号确认前由用户遥控转动底盘读取 `yawRate/heading`。

```bash
pio run -e cboard_imu_rc_diag
```

## 2. 独立航向闭环调试入口

确认 IMU 符号正确后再烧录 `cboard_heading_debug`。该环境在现有遥控联调下板 `cboard_gimbal_rc_lower` 基础上增加 `-DRM2027_CHASSIS_HEADING=1`，保留 D 档上板桥接和底盘操作规则。

```bash
pio run -e cboard_heading_debug
pio run -e cboard_heading_debug -t upload
```

状态日志额外增加 `HEAD` 行，每 500 ms 输出：

```text
HEAD branch=... imuReady=... cal=... fallback=... rateHz=... dt_us=... jitter_us=...
bias=[...] gyro=[...] accel=[...] yawRate=... targetRate=... cmdRate=... intentRate=...
heading=... targetHeading=... recapture=... fault=... scale=... sat=...
```

`branch` 含义：0 待机，1 航向保持，2 手动转向，3 小陀螺，4 IMU 回退（开环转向）。原底盘日志继续给出 `targetRPM`、`cmd`、`rpm`、`iFb`、`iLim` 和 `sat/scale`。

调试顺序：

1. 上电静止约 1 秒。标定完成前 `imuReady=0`，`branch=4`，底盘按原有开环转向工作；标定完成后驾驶时进入保持/手动分支。
2. 遥控 A 上位，左杆直行，确认直行时 `branch=1`，`heading` 保持，`yawRate` 接近 0。
3. 行驶中推右杆横向，确认 `branch=2`、`intentRate=±4.0×杆量`、`yawRate` 跟随 `targetRate`；松杆后 `branch=1`、`targetHeading` 等于松杆时 `heading`，不应跳回旧目标。
4. 原地转向、转向松杆、航向跨越 ±π、B 上位小陀螺（`branch=3`）、小陀螺退出（重新捕获目标）、A 档键鼠/遥控切换。
5. 断开或遮挡 IMU（或观察未标定状态）时 `branch=4`、`fallback=1`、`fault` 增加，底盘退回开环转向；恢复后重新捕获目标。急停、遥控失联、轮反馈失效仍走原有停机/零给定路径。

## 3. 当前参数与限幅

| 项目 | 旧值 | 新值 | 说明 |
| --- | --- | --- | --- |
| `TARGET_MPS` | 1.00 m/s | 1.20 m/s | 平移满杆首轮放宽候选，待实车轮速/电流确认 |
| `TARGET_MANUAL_YAW_RADPS` | 与自转共用 3.00 rad/s | 4.00 rad/s | 手动转向独立配置 |
| `TARGET_SPIN_RADPS` | 3.00 rad/s | 3.00 rad/s | 小陀螺保持旧值 |
| `CLASSIC_MAX_TARGET_RPM` | 无 | 6500 rpm | 四轮目标超过时统一等比缩放并记录 `sat/scale` |
| `CurrentLimit` | 10000 | 10000 | 未确认是瓶颈，保留原值；日志记录 `iLim` 触顶周期 |

航向控制器默认参数在 `Extern/Classic/Chassis_Heading.c`：外环 `Kp=2.0, Ki=0.30, 输出限幅 2.0 rad/s`；中环 `Kp=0.80, Ki=2.0, 前馈=目标角速度, 输出限幅 6.0 rad/s`。

## 4. 限制

- 仅使用板载 BMI088 陀螺仪积分相对航向，无磁力计/视觉绝对航向修正，长时间会漂移；静置漂移需实测记录。
- 上电标定需要底盘静止；运动状态下会重开标定窗口，期间走 IMU 回退分支。
- 当前仅提供独立调试入口 `cboard_heading_debug`，未在默认 `cboard_gimbal_rc_lower` 中启用 `RM2027_CHASSIS_HEADING`，需实车确认符号和参数后再决定是否并入默认联调环境。
