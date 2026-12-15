# 通用 IMU 接口速查

每个使用模块持有自己的配置和句柄。通用层使用传感器坐标系的三轴角速度（rad/s）和单调微秒时间戳，负责静止零偏标定、去偏、单轴相对角积分。BMI088 的 SPI 读写、原始值换算与 C 板接线在采样层。底盘的航向保持、手动转向和电机 PID 由底盘模块处理。

| 接口 | 用法 |
| --- | --- |
| IMU_StructInit(&config) | 填写默认 Z 轴、正向、512 个标定样本和 20 ms 最大积分间隔 |
| IMU_Init(&handle, &config) | 校验并复制本模块配置，开始静止标定 |
| IMU_Update(&handle, gyroRadps, sampleUs) | 每个新样本调用一次。Calibrated 表示零偏就绪，RateRadps 和 AngleRad 是选定轴的角速度和相对角 |
| IMU_InvalidateSample(&handle) | 采样失败时调用，下一有效样本重新建立积分时间基准 |
| IMU_Reset(&handle) | 保留本实例配置，清除相对角与标定历史 |

## 两个模块共享传感器样本

每只物理 IMU 由一个采集模块初始化并读取。两个业务模块可以对同一份新鲜原始角速度和时间戳分别调用 IMU_Update，各自保存零偏、方向和相对角。下例展示第二个模块的配置方式，轴号与正方向应按实际安装姿态选择。

    static IMU_HandleTypeDef pitch;
    IMU_InitTypeDef config;
    IMU_StructInit(&config);
    config.Axis = 1U;
    config.Sign = -1;
    if (!IMU_Init(&pitch, &config)) return;

    /* 每次收到新样本时执行，角速度单位为 rad/s。 */
    IMU_Update(&pitch, gyroRadps, sampleUs);

上电静止完成零偏标定。重复或倒序时间戳会被拒绝，超过 MaxIntervalUs 的间隔跳过积分。AngleRad 表示绕选定传感器轴累计的相对转角，多轴运动中的绝对姿态需要另行解算。

## C 板 BMI088 采集

底盘和独立诊断程序各在自己的固件入口按以下方式调用采集层。可修改 SPI、两个片选、采样周期、新鲜度时限、加速度分频和内嵌 Estimate 配置，再调用初始化函数。

    Imu_Heading_InitTypeDef cfg;
    Imu_Heading_StructInit(&cfg);
    cfg.Spi = &hspi1;
    if (!Imu_Heading_InitConfigured(&imu, &cfg)) return;
    /* 主循环调用 Imu_Heading_Poll(&imu)，读取 imu.Status。 */

现有两参数 Imu_Heading_Init(&imu, &hspi1) 使用相同的 C 板默认配置。共享时可从 Status 取得 SampleValid、GyroRawRadps、LastSampleUs，每个时间戳只分发一次。更换芯片时，由新驱动提供相同单位的样本，通用层仅需 IMU.c 和 IMU.h。

[通用接口](IMU.h) · [BMI088 采样接口](Imu_Heading.h) · [本车航向和诊断](IMU航向使用说明.md)
