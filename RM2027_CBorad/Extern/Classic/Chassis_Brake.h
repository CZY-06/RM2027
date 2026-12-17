/**
  * @file    Chassis_Brake.h
  * @brief   遥控松杆后的四轮制动状态与有符号电流给定。
  */
#ifndef CHASSIS_BRAKE_H
#define CHASSIS_BRAKE_H                     /*!< 防止重复包含 Chassis_Brake.h。 */

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
  bool Active, Still;                       /*!< 制动中、连续处于低速窗口。 */
  uint32_t StartTick, StillTick;             /*!< 制动开始和低速开始时刻，ms。 */
} Chassis_BrakeTypeDef;

bool Chassis_BrakeUpdate(Chassis_BrakeTypeDef *brake, bool allow, const int16_t rpm[4], uint32_t now);
float Chassis_BrakeCurrent(int16_t rpm);
#endif
