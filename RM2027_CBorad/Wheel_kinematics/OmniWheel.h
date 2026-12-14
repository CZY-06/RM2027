/**
  * @file    OmniWheel.h
  * @brief   四轮径向轮轴、45 度对称安装。正轮速沿绕底盘中心逆时针的切向。
  */
#ifndef OMNIWHEEL_H
#define OMNIWHEEL_H                       /*!< 防止重复包含 OmniWheel.h。 */

#include "WheelKinematics.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
  float WheelRadiusM;       /*!< 有效滚动半径，m。 */
  float CentreDistanceM;    /*!< 底盘中心至轮心的距离，m。 */
} OmniWheel_InitTypeDef;

bool OmniWheel_Inverse(const OmniWheel_InitTypeDef *geometry,
                  const ChassisVelocity_TypeDef *velocity, WheelSpeed_TypeDef *wheels);
bool OmniWheel_Forward(const OmniWheel_InitTypeDef *geometry,
                  const WheelSpeed_TypeDef *wheels, ChassisVelocity_TypeDef *velocity);

#ifdef __cplusplus
}
#endif
#endif
