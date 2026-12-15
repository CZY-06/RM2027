/**
  * @file    IMU.h
  * @brief   单轴相对角估计，每个模块独立配置测量轴、方向和零偏标定。
  */
#ifndef RM2027_IMU_H
#define RM2027_IMU_H                      /*!< 防止重复包含 IMU.h。 */

#include <stdbool.h>
#include <stdint.h>

#define IMU_MAX_INTEGRATE_US 20000U       /*!< 默认最大积分间隔，µs。 */
#define IMU_CALIBRATION_SAMPLES 512U      /*!< 默认静止标定样本数。 */
#define IMU_CALIBRATION_SPREAD_RADPS 0.10f /*!< 默认静止窗口三轴峰峰值上限，rad/s。 */

typedef struct
{
  uint8_t Axis;                           /*!< 传感器测量轴，0=X、1=Y、2=Z。 */
  int8_t Sign;                            /*!< 模块正方向，取 +1 或 -1。 */
  uint32_t CalibrationSamples;            /*!< 一次静止标定所需连续样本数。 */
  float CalibrationSpreadRadps;           /*!< 标定窗口内允许的角速度峰峰值，rad/s。 */
  uint32_t MaxIntervalUs;                 /*!< 超过此间隔时跳过积分并重开未完成的标定。 */
} IMU_InitTypeDef;

typedef struct
{
  IMU_InitTypeDef Init;
  bool Calibrated;                        /*!< 已完成静止零偏标定。 */
  float BiasRadps[3], GyroRadps[3];        /*!< 三轴零偏与去偏角速度，rad/s。 */
  float RateRadps, AngleRad;              /*!< 选定轴的角速度与连续相对角。 */
  uint32_t CalibrationRestarts;
  uint32_t CalibrationCount;
  float Sum[3], Min[3], Max[3];
  uint64_t LastSampleUs;
  bool HasSample;
} IMU_HandleTypeDef;

void IMU_StructInit(IMU_InitTypeDef *init);
bool IMU_Init(IMU_HandleTypeDef *handle, const IMU_InitTypeDef *init);
void IMU_Reset(IMU_HandleTypeDef *handle);
void IMU_InvalidateSample(IMU_HandleTypeDef *handle);
bool IMU_Update(IMU_HandleTypeDef *handle, const float gyroRadps[3], uint64_t sampleUs);
#endif
