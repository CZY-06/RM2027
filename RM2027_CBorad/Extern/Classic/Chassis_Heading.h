/**
  * @file    Chassis_Heading.h
  * @brief   底盘车身航向外环与陀螺仪角速度中环。
  */
#ifndef CHASSIS_HEADING_H
#define CHASSIS_HEADING_H                /*!< 防止重复包含 Chassis_Heading.h。 */

#include "PID.h"
#include <stdbool.h>
#include <stdint.h>

typedef enum
{
  CHASSIS_HEADING_DISABLED = 0,          /*!< 底盘待机或未接管。 */
  CHASSIS_HEADING_HOLD,                  /*!< 右杆回中，保持捕获的航向。 */
  CHASSIS_HEADING_MANUAL,                /*!< 右杆或 Q/E 主动给出角速度。 */
  CHASSIS_HEADING_SPIN,                  /*!< 小陀螺连续自转，退出航向保持。 */
  CHASSIS_HEADING_FALLBACK               /*!< IMU 未就绪，退回开环转向给定。 */
} Chassis_Heading_Branch;

typedef struct
{
  float AngleKp;                         /*!< 航向外环比例，rad/s 每 rad。 */
  float AngleKi;                         /*!< 航向外环积分，rad/(s·rad)。 */
  float AngleKd;                         /*!< 航向外环微分，备用。 */
  float AngleOutputLimit;                /*!< 航向外环输出角速度上限，rad/s。 */
  float AngleIntegralLimit;              /*!< 航向外环积分输出上限，rad/s。 */
  float RateKp;                          /*!< 角速度中环比例，无量纲。 */
  float RateKi;                          /*!< 角速度中环积分，1/s。 */
  float RateKd;                          /*!< 角速度中环微分，s。 */
  float RateOutputLimit;                 /*!< 最终旋转速度指令上限，rad/s。 */
  float RateIntegralLimit;               /*!< 角速度中环积分输出上限，rad/s。 */
} Chassis_Heading_Config;

typedef struct
{
  Chassis_Heading_Config Config;         /*!< 当前参数。 */
  PID_HandleTypeDef AnglePID;            /*!< 外环 PID 状态。 */
  PID_HandleTypeDef RatePID;             /*!< 中环 PID 状态。 */
  Chassis_Heading_Branch Branch;         /*!< 当前控制分支。 */
  float TargetHeadingRad;                /*!< 外环目标航向，rad。 */
  float HeadingErrorRad;                 /*!< 最短角差，rad，[-π, π]。 */
  float TargetRateRadps;                 /*!< 中环目标角速度，rad/s。 */
  float CommandRateRadps;                /*!< 送给全向轮逆解的旋转速度，rad/s。 */
  float MeasuredRateRadps;               /*!< 陀螺仪反馈角速度，rad/s。 */
  uint8_t Saturated;                     /*!< 位 0 外环饱和，位 1 中环输出饱和。 */
  uint32_t Recaptures;                   /*!< 重新捕获航向目标的次数。 */
  uint32_t Faults;                       /*!< 进入 IMU 回退分支的次数。 */
} Chassis_Heading_Handle;

void Chassis_Heading_StructInit(Chassis_Heading_Config *config);
bool Chassis_Heading_Init(Chassis_Heading_Handle *handle,
                          const Chassis_Heading_Config *config);
void Chassis_Heading_Reset(Chassis_Heading_Handle *handle);
float Chassis_Heading_Update(Chassis_Heading_Handle *handle,
                             bool active, bool spin, float manualTurnNormalized,
                             float openLoopRateRadps, bool imuReady,
                             float headingRad, float measuredRateRadps, float elapsedS);
#endif
