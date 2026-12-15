/**
  * @file    Imu_Diagnostic.c
  * @brief   只读采样 BMI088，通过 UART1 输出识别、采样率、抖动、零偏和航向。
  */
#include "Imu_Diagnostic.h"
#include "Imu_Heading.h"
#include "spi.h"
#include <stdio.h>
#include <string.h>

#define IMU_REPORT_PERIOD_MS 200U         /*!< 文本输出周期，ms。 */
#define IMU_REPORT_SIZE 640U              /*!< 单行文本缓冲区大小。 */

static Imu_Heading_Handle imu;
static bool initialized;
static char report[IMU_REPORT_SIZE];
static size_t reportLength;
static size_t reportPosition;
static uint32_t lastReportTick;

void ImuDiagnostic_Init(void)
{
  Imu_Heading_InitTypeDef imuConfig;
  Imu_Heading_StructInit(&imuConfig);
  imuConfig.Spi = &hspi1;
  initialized = Imu_Heading_InitConfigured(&imu, &imuConfig);
  reportLength = 0U;
  reportPosition = 0U;
  lastReportTick = HAL_GetTick();
}

void ImuDiagnostic_Poll(void)
{
  if (initialized)
  {
    Imu_Heading_Poll(&imu);
  }
  if (reportPosition < reportLength)
  {
    if ((USART1->SR & USART_SR_TXE) != 0U)
    {
      USART1->DR = (uint8_t)report[reportPosition++];
    }
    return;
  }
  uint32_t now = HAL_GetTick();
  if (now - lastReportTick < IMU_REPORT_PERIOD_MS)
  {
    return;
  }
  lastReportTick = now;
  const Imu_Heading_Status *status = &imu.Status;
  bool healthy = Imu_Heading_IsHealthy(&imu);
  int length = snprintf(report, sizeof(report),
      "IMU boot=%u valid=%u cal=%u state=%u accId=0x%02X gyroId=0x%02X err=0x%lX "
      "samples=%lu errors=%lu gaps=%lu calRestart=%lu rate_hz=%lu "
      "t_us=%llu tick=%lu dt_us=%lu jitter_us=%lu "
      "bias=[%.4f,%.4f,%.4f] raw=[%.4f,%.4f,%.4f] gyro=[%.4f,%.4f,%.4f] "
      "yawRate=%.4f heading=%.4f accel=[%.3f,%.3f,%.3f]\r\n",
      (unsigned)initialized, (unsigned)healthy, (unsigned)status->Calibrated,
      (unsigned)status->State, (unsigned)status->AccelId, (unsigned)status->GyroId,
      (unsigned long)status->ErrorMask, (unsigned long)status->Samples,
      (unsigned long)status->SampleErrors, (unsigned long)status->Gaps,
      (unsigned long)status->CalibrationRestarts, (unsigned long)status->RateHz,
      (unsigned long long)status->LastSampleUs, (unsigned long)status->LastSampleTickMs,
      (unsigned long)status->IntervalUs, (unsigned long)status->JitterUs,
      (double)status->GyroBiasRadps[0], (double)status->GyroBiasRadps[1],
      (double)status->GyroBiasRadps[2],
      (double)status->GyroRawRadps[0], (double)status->GyroRawRadps[1],
      (double)status->GyroRawRadps[2],
      (double)status->GyroRadps[0], (double)status->GyroRadps[1],
      (double)status->GyroRadps[2],
      (double)status->YawRateRadps, (double)status->HeadingRad,
      (double)status->AccelMps2[0], (double)status->AccelMps2[1],
      (double)status->AccelMps2[2]);
  if (length > 0 && (size_t)length < sizeof(report))
  {
    reportLength = (size_t)length;
    reportPosition = 0U;
  }
}
