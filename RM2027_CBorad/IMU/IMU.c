/**
  * @file    IMU.c
  * @brief   从带时间戳的三轴角速度样本估计选定轴的相对角。
  */
#include "IMU.h"
#include <math.h>
#include <stddef.h>

/** @brief 填写默认 Z 轴正向配置，调用方可在初始化实例前修改。 */
void IMU_StructInit(IMU_InitTypeDef *init)
{
  if (init != NULL)
    *init = (IMU_InitTypeDef){.Axis = 2U, .Sign = 1, .CalibrationSamples = IMU_CALIBRATION_SAMPLES,
        .CalibrationSpreadRadps = IMU_CALIBRATION_SPREAD_RADPS, .MaxIntervalUs = IMU_MAX_INTEGRATE_US};
}

/** @brief 校验并复制配置。无效配置保留原实例。 */
bool IMU_Init(IMU_HandleTypeDef *handle, const IMU_InitTypeDef *init)
{
  if (handle == NULL || init == NULL || init->Axis >= 3U || (init->Sign != 1 && init->Sign != -1) ||
      init->CalibrationSamples == 0U || !isfinite(init->CalibrationSpreadRadps) ||
      init->CalibrationSpreadRadps < 0.0f || init->MaxIntervalUs == 0U) return false;
  *handle = (IMU_HandleTypeDef){.Init = *init};
  return true;
}

/** @brief 保留配置，清零角度与标定历史，重新进行静止标定。 */
void IMU_Reset(IMU_HandleTypeDef *handle)
{
  if (handle != NULL) *handle = (IMU_HandleTypeDef){.Init = handle->Init};
}

/** @brief 丢弃未完成的标定窗口，下一有效样本重新建立积分时间基准。 */
void IMU_InvalidateSample(IMU_HandleTypeDef *handle)
{
  if (handle == NULL) return;
  handle->HasSample = false;
  if (handle->CalibrationCount != 0U)
  {
    handle->CalibrationRestarts++;
    handle->CalibrationCount = 0U;
  }
}

/**
  * @brief  接收一个新样本，标定完成后按选定轴和实际间隔积分。
  * @param  gyroRadps 传感器坐标系三轴原始角速度，rad/s。
  * @param  sampleUs 单调递增的采样时间戳，µs。
  * @retval true 样本已处理，标定进度见 Calibrated。
  */
bool IMU_Update(IMU_HandleTypeDef *handle, const float gyroRadps[3], uint64_t sampleUs)
{
  if (handle == NULL || handle->Init.CalibrationSamples == 0U) return false;
  if (gyroRadps == NULL || !isfinite(gyroRadps[0]) || !isfinite(gyroRadps[1]) || !isfinite(gyroRadps[2]))
  {
    IMU_InvalidateSample(handle);
    return false;
  }
  if (handle->HasSample && sampleUs <= handle->LastSampleUs) return false;
  uint64_t dt = handle->HasSample ? sampleUs - handle->LastSampleUs : 0U;
  if (dt > handle->Init.MaxIntervalUs)
  {
    IMU_InvalidateSample(handle);
    dt = 0U;
  }
  handle->HasSample = true;
  handle->LastSampleUs = sampleUs;
  if (!handle->Calibrated)
  {
    for (unsigned i = 0; i < 3U; ++i)
    {
      if (handle->CalibrationCount == 0U)
      {
        handle->Min[i] = handle->Max[i] = gyroRadps[i];
        handle->Sum[i] = 0.0f;
      }
      handle->Min[i] = fminf(handle->Min[i], gyroRadps[i]);
      handle->Max[i] = fmaxf(handle->Max[i], gyroRadps[i]);
      if (handle->Max[i] - handle->Min[i] > handle->Init.CalibrationSpreadRadps)
      {
        handle->CalibrationCount = 0U;
        handle->CalibrationRestarts++;
        return true;
      }
      handle->Sum[i] += gyroRadps[i];
    }
    if (++handle->CalibrationCount == handle->Init.CalibrationSamples)
    {
      for (unsigned i = 0; i < 3U; ++i)
        handle->BiasRadps[i] = handle->Sum[i] / (float)handle->CalibrationCount;
      handle->CalibrationCount = 0U;
      handle->Calibrated = true;
    }
    return true;
  }
  for (unsigned i = 0; i < 3U; ++i) handle->GyroRadps[i] = gyroRadps[i] - handle->BiasRadps[i];
  handle->RateRadps = handle->Init.Sign * handle->GyroRadps[handle->Init.Axis];
  handle->AngleRad += handle->RateRadps * ((float)dt * 0.000001f);
  return true;
}
