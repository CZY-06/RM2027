/**
  * @file    Chassis_SpeedControl.c
  * @brief   转子 rpm 反馈闭环，输出 C620 电流原始给定。
  */
#include "Chassis_SpeedControl.h"
#include <math.h>
#include <stddef.h>

static float Limit(float value, float maximum)
{
  return fminf(maximum, fmaxf(-maximum, value));
}

/**
  * @brief  填写当前悬空、未安装云台底盘的调试初值。
  * @param  init 接收默认参数的结构体。
  */
void Chassis_SpeedControl_StructInit(Chassis_SpeedControl_InitTypeDef *init)
{
  if (init == NULL) return;
  *init = (Chassis_SpeedControl_InitTypeDef){
    .Kp = 2.0f,
    .Ki = 10.0f,
    .CurrentLimit = 900.0f,
    .IntegralLimit = 900.0f,
    .StartCurrent = 900.0f,
    .StartDurationS = 0.150f,
    .StartReleaseRPM = 30.0f,
    .StoppedRPM = 5.0f,
    .TargetDeadbandRPM = 1.0f
  };
}

/**
  * @brief  检查配置并初始化一个轮子的控制器。
  * @param  handle 独立轮位句柄。
  * @param  init PI 和起转参数，电流均使用 C620 原始单位。
  * @retval true 配置有效，false 参数无效。
  */
bool Chassis_SpeedControl_Init(Chassis_SpeedControl_HandleTypeDef *handle,
                              const Chassis_SpeedControl_InitTypeDef *init)
{
  if (handle == NULL || init == NULL) return false;
  if (!isfinite(init->Kp) || init->Kp < 0.0f ||
      !isfinite(init->Ki) || init->Ki < 0.0f ||
      !isfinite(init->CurrentLimit) || init->CurrentLimit <= 0.0f || init->CurrentLimit > 16384.0f ||
      !isfinite(init->IntegralLimit) || init->IntegralLimit < 0.0f ||
      init->IntegralLimit > init->CurrentLimit ||
      !isfinite(init->StartCurrent) || init->StartCurrent < 0.0f ||
      init->StartCurrent > init->CurrentLimit ||
      !isfinite(init->StartDurationS) || init->StartDurationS < 0.0f ||
      !isfinite(init->StartReleaseRPM) || init->StartReleaseRPM <= 0.0f ||
      !isfinite(init->StoppedRPM) || init->StoppedRPM < 0.0f ||
      !isfinite(init->TargetDeadbandRPM) || init->TargetDeadbandRPM < 0.0f)
  {
    return false;
  }
  *handle = (Chassis_SpeedControl_HandleTypeDef){.Init = *init};
  return true;
}

/** @brief 停车、失联或控制来源切换时清除本轮积分和起转状态。 */
void Chassis_SpeedControl_Reset(Chassis_SpeedControl_HandleTypeDef *handle)
{
  if (handle == NULL) return;
  handle->Integral = 0.0f;
  handle->PreviousTargetRPM = 0.0f;
  handle->StartElapsedS = 0.0f;
  handle->StartPending = false;
  handle->Starting = false;
}

/**
  * @brief  按实际采样间隔计算电流，输出饱和时抑制同向积分累积。
  * @param  handle 已初始化的轮位句柄。
  * @param  targetRPM 减速器前的目标转子转速，rpm。
  * @param  measuredRPM CAN 反馈的转子转速，rpm。
  * @param  elapsedS 本次与上次计算的间隔，s。
  * @retval 有符号 C620 电流原始给定。
  */
float Chassis_SpeedControl_Update(Chassis_SpeedControl_HandleTypeDef *handle,
                                 float targetRPM, float measuredRPM, float elapsedS)
{
  if (handle == NULL) return 0.0f;
  const Chassis_SpeedControl_InitTypeDef *init = &handle->Init;
  handle->Starting = false;
  if (!isfinite(targetRPM) || !isfinite(measuredRPM) ||
      !isfinite(elapsedS) || elapsedS <= 0.0f ||
      fabsf(targetRPM) <= init->TargetDeadbandRPM)
  {
    Chassis_SpeedControl_Reset(handle);
    return 0.0f;
  }

  /* 新起步和换向使用新的积分状态。仍在反向转动时先由 PI 减速。 */
  if (fabsf(handle->PreviousTargetRPM) <= init->TargetDeadbandRPM ||
      (targetRPM > 0.0f) != (handle->PreviousTargetRPM > 0.0f))
  {
    Chassis_SpeedControl_Reset(handle);
    handle->StartPending = true;
  }
  handle->PreviousTargetRPM = targetRPM;
  float direction = targetRPM > 0.0f ? 1.0f : -1.0f;
  float releaseRPM = fminf(init->StartReleaseRPM, fabsf(targetRPM) * 0.5f);
  if (direction * measuredRPM >= releaseRPM || handle->StartElapsedS >= init->StartDurationS)
  {
    handle->StartPending = false;
  }

  float error = targetRPM - measuredRPM;
  float proportional = init->Kp * error;
  if (handle->StartPending && direction * measuredRPM >= -init->StoppedRPM)
  {
    handle->Starting = true;
    handle->StartElapsedS += elapsedS;
    float output = direction * init->StartCurrent;
    /* 积分跟踪起转输出，使退出起转辅助时的电流连续衔接。 */
    handle->Integral = Limit(output - proportional, init->IntegralLimit);
    return output;
  }

  float integral = Limit(handle->Integral + init->Ki * error * elapsedS, init->IntegralLimit);
  float output = proportional + integral;
  /* 输出饱和时允许反向误差消退积分，阻止同向误差继续累积。 */
  if (!((output > init->CurrentLimit && error > 0.0f) ||
        (output < -init->CurrentLimit && error < 0.0f)))
  {
    handle->Integral = integral;
  }
  return Limit(proportional + handle->Integral, init->CurrentLimit);
}
