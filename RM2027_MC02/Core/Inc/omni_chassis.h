/**
  * @file    omni_chassis.h
  * @brief   四轮 X 布局全向底盘，车体系 x 向前、y 向左、逆时针为正。
  */
#ifndef OMNI_CHASSIS_H
#define OMNI_CHASSIS_H

#include "3508_Driver.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
  OMNI_FRONT_LEFT, OMNI_FRONT_RIGHT, OMNI_REAR_LEFT, OMNI_REAR_RIGHT,
  OMNI_WHEEL_COUNT
} OmniWheel;

typedef struct
{
  float WheelRadiusM;          /*!< 轮子有效滚动半径，单位 m。 */
  float CentreDistanceM;       /*!< 中心到轮心距离，单位 m；轮子切向安装。 */
  float Reduction;             /*!< 转子转数 / 车轮转数，含全部传动。 */
  float MaxRotorRPM;           /*!< 四轮等比例限速的转子 rpm 上限。 */
  float Kp;                    /*!< 电流给定原始值 / rpm。 */
  float Ki;                    /*!< 电流给定原始值 / (rpm·s)。 */
  int16_t CurrentLimit;        /*!< 每轮电流给定上限，1 至 16384。 */
  uint8_t MotorID[OMNI_WHEEL_COUNT]; /*!< 同一 C620 指令组中的四个不同 ID。 */
  int8_t Direction[OMNI_WHEEL_COUNT]; /*!< 正转反馈与逆时针切向一致为 +1，否则 -1。 */
} OmniChassis_InitTypeDef;

void OmniChassis_StructInit(OmniChassis_InitTypeDef *config);
HAL_StatusTypeDef OmniChassis_Init(FDCAN_HandleTypeDef *can, const OmniChassis_InitTypeDef *config);
HAL_StatusTypeDef OmniChassis_SetVelocity(float forwardMps, float leftMps, float yawRadps);
void OmniChassis_Stop(void);
HAL_StatusTypeDef OmniChassis_Update(void);

#ifdef __cplusplus
}
#endif
#endif
