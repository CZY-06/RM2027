/**
  * @file    Chassis_Heading.c
  * @brief   航向外环、角速度中环与 IMU 回退状态管理。
  */
#include "Classic/Chassis_Heading.h"
#include <math.h>
#include <stddef.h>

#define TWO_PI_RAD 6.28318530717958647692f /*!< 2π，用于最短角差归一化。 */
#define MANUAL_EPSILON 0.001f              /*!< 判定右杆有效转向的归一化阈值。 */

static float Clamp(float value, float limit)
{
  if (!isfinite(value) || !isfinite(limit) || limit <= 0.0f)
  {
    return 0.0f;
  }
  if (value > limit) return limit;
  if (value < -limit) return -limit;
  return value;
}

void Chassis_Heading_StructInit(Chassis_Heading_Config *config)
{
  if (config == NULL)
  {
    return;
  }
  *config = (Chassis_Heading_Config){
    .AngleKp = 2.0f,
    .AngleKi = 0.30f,
    .AngleKd = 0.0f,
    .AngleOutputLimit = 2.0f,
    .AngleIntegralLimit = 0.50f,
    .RateKp = 0.80f,
    .RateKi = 2.0f,
    .RateKd = 0.0f,
    .RateOutputLimit = 6.0f,
    .RateIntegralLimit = 0.80f
  };
}

static bool ValidConfig(const Chassis_Heading_Config *config)
{
  return config != NULL && isfinite(config->AngleKp) && config->AngleKp >= 0.0f &&
      isfinite(config->AngleKi) && config->AngleKi >= 0.0f &&
      isfinite(config->AngleKd) && config->AngleKd >= 0.0f &&
      isfinite(config->AngleOutputLimit) && config->AngleOutputLimit > 0.0f &&
      isfinite(config->AngleIntegralLimit) && config->AngleIntegralLimit >= 0.0f &&
      config->AngleIntegralLimit <= config->AngleOutputLimit &&
      isfinite(config->RateKp) && config->RateKp >= 0.0f &&
      isfinite(config->RateKi) && config->RateKi >= 0.0f &&
      isfinite(config->RateKd) && config->RateKd >= 0.0f &&
      isfinite(config->RateOutputLimit) && config->RateOutputLimit > 0.0f &&
      isfinite(config->RateIntegralLimit) && config->RateIntegralLimit >= 0.0f &&
      config->RateIntegralLimit <= config->RateOutputLimit;
}

bool Chassis_Heading_Init(Chassis_Heading_Handle *handle,
                          const Chassis_Heading_Config *config)
{
  if (handle == NULL || !ValidConfig(config))
  {
    return false;
  }
  PID_InitTypeDef angleInit = {
    .Kp = config->AngleKp,
    .Ki = config->AngleKi,
    .Kd = config->AngleKd,
    .OutputLimit = config->AngleOutputLimit,
    .IntegralLimit = config->AngleIntegralLimit,
    .Optimization = {
      .FeedforwardEnabled = false,
      .AntiWindup = PID_ANTI_WINDUP_CONDITIONAL
    }
  };
  PID_InitTypeDef rateInit = {
    .Kp = config->RateKp,
    .Ki = config->RateKi,
    .Kd = config->RateKd,
    .OutputLimit = config->RateOutputLimit,
    .IntegralLimit = config->RateIntegralLimit,
    .Optimization = {
      .FeedforwardEnabled = true,
      .AntiWindup = PID_ANTI_WINDUP_CONDITIONAL
    }
  };
  Chassis_Heading_Handle fresh = {.Config = *config};
  if (!PID_Init(&fresh.AnglePID, &angleInit) || !PID_Init(&fresh.RatePID, &rateInit))
  {
    return false;
  }
  fresh.Branch = CHASSIS_HEADING_DISABLED;
  *handle = fresh;
  return true;
}

void Chassis_Heading_Reset(Chassis_Heading_Handle *handle)
{
  if (handle == NULL)
  {
    return;
  }
  PID_Reset(&handle->AnglePID);
  PID_Reset(&handle->RatePID);
  handle->Branch = CHASSIS_HEADING_DISABLED;
  handle->TargetHeadingRad = 0.0f;
  handle->HeadingErrorRad = 0.0f;
  handle->TargetRateRadps = 0.0f;
  handle->CommandRateRadps = 0.0f;
  handle->Saturated = 0U;
}

static void EnterBranch(Chassis_Heading_Handle *handle, Chassis_Heading_Branch branch,
                        float headingRad)
{
  if (handle->Branch == branch)
  {
    return;
  }
  handle->Branch = branch;
  PID_Reset(&handle->AnglePID);
  PID_Reset(&handle->RatePID);
  if (branch == CHASSIS_HEADING_MANUAL || branch == CHASSIS_HEADING_SPIN ||
      branch == CHASSIS_HEADING_HOLD)
  {
    handle->TargetHeadingRad = headingRad;
    handle->Recaptures++;
  }
}

/**
  * @brief  每个底盘控制周期更新三层中的外环和中环。
  * @param  active 底盘已接管且不在待机/停止。
  * @param  spin 小陀螺请求。
  * @param  manualTurnNormalized 右杆或键鼠转向比例，-1 至 1。
  * @param  openLoopRateRadps 手动或小陀螺目标角速度，也是 IMU 回退给定。
  * @param  imuReady 已标定且采样新鲜。
  * @param  headingRad 相对航向，rad，连续累计。
  * @param  measuredRateRadps 车体竖直轴角速度反馈，rad/s。
  * @param  elapsedS 实际控制间隔，s。
  * @retval 送给全向轮逆解的最终旋转速度指令，rad/s。
  */
float Chassis_Heading_Update(Chassis_Heading_Handle *handle,
                             bool active, bool spin, float manualTurnNormalized,
                             float openLoopRateRadps, bool imuReady,
                             float headingRad, float measuredRateRadps, float elapsedS)
{
  if (handle == NULL)
  {
    return 0.0f;
  }
  const Chassis_Heading_Config *config = &handle->Config;
  if (!isfinite(elapsedS) || elapsedS <= 0.0f || elapsedS > 0.2f)
  {
    Chassis_Heading_Reset(handle);
    return 0.0f;
  }
  float openLoop = isfinite(openLoopRateRadps)
      ? Clamp(openLoopRateRadps, config->RateOutputLimit) : 0.0f;
  float measured = isfinite(measuredRateRadps) ? measuredRateRadps : 0.0f;
  handle->MeasuredRateRadps = measured;
  handle->Saturated = 0U;

  if (!active)
  {
    if (handle->Branch != CHASSIS_HEADING_DISABLED)
    {
      Chassis_Heading_Reset(handle);
    }
    if (isfinite(headingRad))
    {
      handle->TargetHeadingRad = headingRad;
    }
    return 0.0f;
  }

  if (!imuReady || !isfinite(headingRad))
  {
    if (handle->Branch != CHASSIS_HEADING_FALLBACK)
    {
      handle->Branch = CHASSIS_HEADING_FALLBACK;
      PID_Reset(&handle->AnglePID);
      PID_Reset(&handle->RatePID);
      handle->Faults++;
    }
    if (isfinite(headingRad))
    {
      /* 恢复后重新捕获，避免跳回旧航向。 */
      handle->TargetHeadingRad = headingRad;
    }
    handle->HeadingErrorRad = 0.0f;
    handle->TargetRateRadps = openLoop;
    handle->CommandRateRadps = openLoop;
    if (fabsf(openLoopRateRadps) >= config->RateOutputLimit)
    {
      handle->Saturated = 2U;
    }
    return openLoop;
  }

  float manual = isfinite(manualTurnNormalized) ? manualTurnNormalized : 0.0f;
  Chassis_Heading_Branch desired = spin ? CHASSIS_HEADING_SPIN
      : (fabsf(manual) > MANUAL_EPSILON ? CHASSIS_HEADING_MANUAL : CHASSIS_HEADING_HOLD);
  EnterBranch(handle, desired, headingRad);

  if (desired == CHASSIS_HEADING_HOLD)
  {
    if (!isfinite(handle->TargetHeadingRad))
    {
      handle->TargetHeadingRad = headingRad;
    }
    float error = remainderf(handle->TargetHeadingRad - headingRad, TWO_PI_RAD);
    handle->HeadingErrorRad = error;
    /* 用与目标等价的最近航向角送入 PID，保证跨 ±π 只走最短角差。 */
    float nearestFeedback = handle->TargetHeadingRad - error;
    float rate = PID_Calculate(&handle->AnglePID, handle->TargetHeadingRad,
                               nearestFeedback, elapsedS);
    if (!isfinite(rate))
    {
      PID_Reset(&handle->AnglePID);
      rate = 0.0f;
    }
    if (fabsf(rate) >= config->AngleOutputLimit)
    {
      handle->Saturated |= 1U;
    }
    handle->TargetRateRadps = rate;
  }
  else
  {
    /* 手动转向和小陀螺期间持续跟随当前航向，松杆/退出时从此处重新捕获。 */
    handle->TargetHeadingRad = headingRad;
    handle->HeadingErrorRad = 0.0f;
    handle->TargetRateRadps = openLoop;
  }

  float command = PID_CalculateWithFeedforward(&handle->RatePID, handle->TargetRateRadps,
                                               measured, handle->TargetRateRadps, elapsedS);
  if (!isfinite(command))
  {
    PID_Reset(&handle->RatePID);
    command = 0.0f;
  }
  command = Clamp(command, config->RateOutputLimit);
  if (fabsf(command) >= config->RateOutputLimit)
  {
    handle->Saturated |= 2U;
  }
  handle->CommandRateRadps = command;
  return command;
}
