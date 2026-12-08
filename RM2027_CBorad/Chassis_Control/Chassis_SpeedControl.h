/**
  * @file    Chassis_SpeedControl.h
  * @brief   单轮转子速度 PI，带限时起转辅助。每个轮子使用独立句柄。
  */
#ifndef CHASSIS_SPEED_CONTROL_H
#define CHASSIS_SPEED_CONTROL_H

#include <stdbool.h>

typedef struct
{
  float Kp;                 /*!< 比例系数，电流原始单位 / rpm。 */
  float Ki;                 /*!< 积分系数，电流原始单位 / (rpm * s)。 */
  float CurrentLimit;       /*!< 输出电流绝对值上限，C620 原始单位。 */
  float IntegralLimit;      /*!< 积分输出绝对值上限，C620 原始单位。 */
  float StartCurrent;       /*!< 起转阶段电流绝对值，C620 原始单位。 */
  float StartDurationS;     /*!< 起转辅助的最长持续时间，s。 */
  float StartReleaseRPM;    /*!< 沿目标方向达到此转速后退出起转辅助，rpm。 */
  float StoppedRPM;         /*!< 反向转速绝对值小于此值时允许起转辅助，rpm。 */
  float TargetDeadbandRPM;  /*!< 目标转速绝对值不超过此值时清零输出和积分，rpm。 */
} Chassis_SpeedControl_InitTypeDef;

typedef struct
{
  Chassis_SpeedControl_InitTypeDef Init; /*!< 初始化参数，可按轮位分别设置。 */
  float Integral;                      /*!< 积分项当前输出。 */
  float PreviousTargetRPM;             /*!< 上一次目标，用于识别起步和换向。 */
  float StartElapsedS;                 /*!< 本次已施加起转辅助的时间。 */
  bool StartPending;                   /*!< 等待起转或正在起转。 */
  bool Starting;                       /*!< 本周期正在输出起转辅助电流。 */
} Chassis_SpeedControl_HandleTypeDef;

void Chassis_SpeedControl_StructInit(Chassis_SpeedControl_InitTypeDef *init);
bool Chassis_SpeedControl_Init(Chassis_SpeedControl_HandleTypeDef *handle,
                              const Chassis_SpeedControl_InitTypeDef *init);
void Chassis_SpeedControl_Reset(Chassis_SpeedControl_HandleTypeDef *handle);
float Chassis_SpeedControl_Update(Chassis_SpeedControl_HandleTypeDef *handle,
                                 float targetRPM, float measuredRPM, float elapsedS);

#endif
