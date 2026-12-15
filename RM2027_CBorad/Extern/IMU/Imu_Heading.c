/**
  * @file    Imu_Heading.c
  * @brief   BMI088 轮询采样、静态零偏估计和相对航向积分。
  */
#include "IMU/Imu_Heading.h"
#include <math.h>
#include <string.h>

#if defined(RM2027_HOST_TEST)
extern uint64_t Imu_HostNowUs(void);
#endif

static uint32_t calibrationCount;
static float calibrationSum[3];
static float calibrationMin[3];
static float calibrationMax[3];
static uint64_t lastAttemptUs;
static bool attempted;
static uint64_t rateWindowStartUs;
static uint32_t rateWindowCount;
static uint64_t statWindowStartUs;
static bool statWindowStarted;
static uint32_t accelDivider;

/** @brief 返回单调递增的微秒时间戳；目标板扩展 32 位 DWT 周期计数器，避免约 25 s 回绕。 */
static uint64_t NowUs(void)
{
#if defined(RM2027_HOST_TEST)
  return Imu_HostNowUs();
#else
  static bool enabled;
  static uint32_t previousCycles;
  static uint64_t totalCycles;
  if (!enabled)
  {
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0U;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    previousCycles = 0U;
    totalCycles = 0U;
    enabled = true;
  }
  uint32_t cycles = DWT->CYCCNT;
  totalCycles += (uint32_t)(cycles - previousCycles);
  previousCycles = cycles;
  return totalCycles / (SystemCoreClock / 1000000U);
#endif
}

float Imu_Heading_WrapRad(float angleRad)
{
  if (!isfinite(angleRad))
  {
    return 0.0f;
  }
  return remainderf(angleRad, 6.28318530717958647692f);
}

static void ResetCalibration(void)
{
  calibrationCount = 0U;
  for (unsigned axis = 0U; axis < 3U; ++axis)
  {
    calibrationSum[axis] = 0.0f;
    calibrationMin[axis] = 0.0f;
    calibrationMax[axis] = 0.0f;
  }
}

static void ResetWindowStats(uint64_t nowUs)
{
  statWindowStarted = true;
  statWindowStartUs = nowUs;
}

static void RestartStatistics(void)
{
  statWindowStarted = false;
  rateWindowStartUs = 0U;
  rateWindowCount = 0U;
}

/**
  * @brief  初始化 SPI 设备并进入静止零偏采样状态。
  * @note   调用前需完成 MX_SPI1_Init 和 GPIO 初始化，PA4/PB0 片选空闲为高。
  */
bool Imu_Heading_Init(Imu_Heading_Handle *handle, SPI_HandleTypeDef *spi)
{
  if (handle == NULL || spi == NULL)
  {
    return false;
  }
  *handle = (Imu_Heading_Handle){0};
  handle->Status.State = IMU_HEADING_NOT_INIT;
  (void)NowUs();
  if (!BMI088_Init(&handle->Status.Device, spi, GPIOA, GPIO_PIN_4, GPIOB, GPIO_PIN_0))
  {
    handle->Status.State = IMU_HEADING_INIT_ERROR;
    handle->Status.AccelId = handle->Status.Device.AccelId;
    handle->Status.GyroId = handle->Status.Device.GyroId;
    handle->Status.ErrorMask = handle->Status.Device.ErrorMask;
    handle->Status.Calibrated = false;
    handle->Status.Healthy = false;
    return false;
  }
  handle->Status.AccelId = handle->Status.Device.AccelId;
  handle->Status.GyroId = handle->Status.Device.GyroId;
  handle->Status.ErrorMask = handle->Status.Device.ErrorMask;
  handle->Status.State = IMU_HEADING_CALIBRATING;
  ResetCalibration();
  RestartStatistics();
  lastAttemptUs = 0U;
  attempted = false;
  accelDivider = 0U;
  return true;
}

static bool AcceptCalibrationSample(Imu_Heading_Handle *handle, const float angularRate[3])
{
  if (calibrationCount == 0U)
  {
    for (unsigned axis = 0U; axis < 3U; ++axis)
    {
      calibrationMin[axis] = angularRate[axis];
      calibrationMax[axis] = angularRate[axis];
    }
  }
  for (unsigned axis = 0U; axis < 3U; ++axis)
  {
    if (angularRate[axis] < calibrationMin[axis])
    {
      calibrationMin[axis] = angularRate[axis];
    }
    if (angularRate[axis] > calibrationMax[axis])
    {
      calibrationMax[axis] = angularRate[axis];
    }
    calibrationSum[axis] += angularRate[axis];
  }
  calibrationCount++;
  for (unsigned axis = 0U; axis < 3U; ++axis)
  {
    if (calibrationMax[axis] - calibrationMin[axis] > IMU_CALIBRATION_SPREAD_RADPS)
    {
      handle->Status.CalibrationRestarts++;
      ResetCalibration();
      return false;
    }
  }
  if (calibrationCount >= IMU_CALIBRATION_SAMPLES)
  {
    for (unsigned axis = 0U; axis < 3U; ++axis)
    {
      handle->Status.GyroBiasRadps[axis] = calibrationSum[axis] / (float)calibrationCount;
    }
    handle->Status.Calibrated = true;
    handle->Status.State = IMU_HEADING_READY;
    handle->Status.HeadingRad = 0.0f;
    handle->Status.YawRateRadps = 0.0f;
    ResetCalibration();
    return true;
  }
  return false;
}

static void ReadAccelSample(Imu_Heading_Handle *handle)
{
  int16_t raw[3];
  if (!BMI088_ReadAccel(&handle->Status.Device, raw))
  {
    handle->Status.SampleErrors++;
    return;
  }
  for (unsigned axis = 0U; axis < 3U; ++axis)
  {
    handle->Status.AccelMps2[axis] = (float)raw[axis] * BMI088_ACCEL_MPS2_PER_LSB;
  }
  handle->Status.AccelSamples++;
}

/**
  * @brief  主循环高频调用；每 1 ms 读取一帧陀螺仪，按实际采样间隔积分航向。
  */
void Imu_Heading_Poll(Imu_Heading_Handle *handle)
{
  if (handle == NULL)
  {
    return;
  }
  Imu_Heading_Status *status = &handle->Status;
  if (status->State == IMU_HEADING_NOT_INIT || status->State == IMU_HEADING_INIT_ERROR)
  {
    status->Healthy = false;
    return;
  }

  uint64_t nowUs = NowUs();
  uint32_t tick = HAL_GetTick();
  if (attempted && nowUs - lastAttemptUs < IMU_SAMPLE_PERIOD_US)
  {
    status->Healthy = status->Calibrated &&
        (tick - status->LastSampleTickMs <= IMU_FRESH_TIMEOUT_MS);
    return;
  }
  lastAttemptUs = nowUs;
  attempted = true;

  uint8_t block[8] = {0};
  if (!BMI088_ReadGyroBlock(&status->Device, block) ||
      block[0] != BMI088_GYRO_CHIP_ID_VALUE)
  {
    status->SampleErrors++;
    status->SampleValid = false;
    status->Healthy = false;
    if (calibrationCount != 0U)
    {
      status->CalibrationRestarts++;
      ResetCalibration();
    }
    return;
  }

  uint64_t previousSampleUs = status->LastSampleUs;
  bool hadPrevious = status->Samples != 0U;
  uint32_t intervalUs = hadPrevious ? (uint32_t)(nowUs - previousSampleUs) : 0U;
  if (hadPrevious && intervalUs > IMU_MAX_INTEGRATE_US)
  {
    status->Gaps++;
  }
  status->SampleValid = true;
  status->Samples++;
  status->LastSampleUs = nowUs;
  status->LastSampleTickMs = tick;

  int16_t raw[3];
  for (unsigned axis = 0U; axis < 3U; ++axis)
  {
    raw[axis] = (int16_t)(((uint16_t)block[2U + axis * 2U + 1U] << 8) |
                          block[2U + axis * 2U]);
    status->GyroRawRadps[axis] = (float)raw[axis] * BMI088_GYRO_RADPS_PER_LSB;
  }

  if (status->Calibrated)
  {
    for (unsigned axis = 0U; axis < 3U; ++axis)
    {
      status->GyroRadps[axis] = status->GyroRawRadps[axis] - status->GyroBiasRadps[axis];
    }
    status->YawRateRadps = RM2027_IMU_YAW_SIGN * status->GyroRadps[RM2027_IMU_YAW_AXIS];
    if (hadPrevious && intervalUs <= IMU_MAX_INTEGRATE_US)
    {
      status->IntervalUs = intervalUs;
      status->HeadingRad += status->YawRateRadps * (float)intervalUs * 0.000001f;
      if (!statWindowStarted)
      {
        ResetWindowStats(nowUs);
        status->MinIntervalUs = intervalUs;
        status->MaxIntervalUs = intervalUs;
        status->JitterUs = 0U;
      }
      else
      {
        if (intervalUs < status->MinIntervalUs)
        {
          status->MinIntervalUs = intervalUs;
        }
        if (intervalUs > status->MaxIntervalUs)
        {
          status->MaxIntervalUs = intervalUs;
        }
        uint32_t deviation = intervalUs > IMU_SAMPLE_PERIOD_US
            ? intervalUs - IMU_SAMPLE_PERIOD_US
            : IMU_SAMPLE_PERIOD_US - intervalUs;
        if (deviation > status->JitterUs)
        {
          status->JitterUs = deviation;
        }
      }
    }
    if (!statWindowStarted)
    {
      ResetWindowStats(nowUs);
    }
    if (nowUs - statWindowStartUs >= 1000000U)
    {
      status->MinIntervalUs = 0xFFFFFFFFU;
      status->MaxIntervalUs = 0U;
      status->JitterUs = 0U;
      statWindowStartUs = nowUs;
    }
    if (rateWindowStartUs == 0U)
    {
      rateWindowStartUs = nowUs;
      rateWindowCount = 0U;
    }
    rateWindowCount++;
    uint64_t rateElapsed = nowUs - rateWindowStartUs;
    if (rateElapsed >= 1000000U)
    {
      status->RateHz = (uint32_t)((uint64_t)rateWindowCount * 1000000U / rateElapsed);
      rateWindowStartUs = nowUs;
      rateWindowCount = 0U;
    }
    accelDivider++;
    if (accelDivider >= 16U)
    {
      accelDivider = 0U;
      ReadAccelSample(handle);
    }
  }
  else
  {
    float rawRadps[3];
    for (unsigned axis = 0U; axis < 3U; ++axis)
    {
      rawRadps[axis] = status->GyroRawRadps[axis];
    }
    (void)AcceptCalibrationSample(handle, rawRadps);
    accelDivider++;
    if (accelDivider >= 16U)
    {
      accelDivider = 0U;
      ReadAccelSample(handle);
    }
  }

  status->Healthy = status->Calibrated &&
      (tick - status->LastSampleTickMs <= IMU_FRESH_TIMEOUT_MS);
}

bool Imu_Heading_IsHealthy(Imu_Heading_Handle *handle)
{
  if (handle == NULL)
  {
    return false;
  }
  Imu_Heading_Status *status = &handle->Status;
  status->Healthy = status->State == IMU_HEADING_READY && status->Calibrated &&
      status->Samples != 0U &&
      (uint32_t)(HAL_GetTick() - status->LastSampleTickMs) <= IMU_FRESH_TIMEOUT_MS;
  return status->Healthy;
}
