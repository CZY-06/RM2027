/**
  * @file    Upper_Motor_Config.h
  * @brief   上板云台组与 Shoot 组的独立测试配置。
  */
#ifndef UPPER_MOTOR_CONFIG_H
#define UPPER_MOTOR_CONFIG_H

#include "DM_J4310_2EC_Driver.h"
#include "3508_Driver.h"

#define UPPER_FOLD_CAN_ID       1U
#define UPPER_FOLD_MASTER_ID    1U
#define UPPER_PITCH_CAN_ID      2U
#define UPPER_PITCH_MASTER_ID   2U
#define UPPER_FRICTION_RIGHT_ID 3U
#define UPPER_FRICTION_LEFT_ID  4U
#define UPPER_FRICTION_REDUCTION 1.0f

typedef struct
{
  DMJ4310_HandleTypeDef Fold;
  DMJ4310_HandleTypeDef Pitch;
} UpperGimbal_HandleTypeDef;

typedef struct
{
  M3508_HandleTypeDef FrictionRight;
  M3508_HandleTypeDef FrictionLeft;
} UpperShoot_HandleTypeDef;

HAL_StatusTypeDef UpperGimbal_Init(UpperGimbal_HandleTypeDef *motors, CAN_HandleTypeDef *can);
HAL_StatusTypeDef UpperShoot_Init(UpperShoot_HandleTypeDef *motors, CAN_HandleTypeDef *can);

#endif
