/**
  * @file    Fold_Angle_Test.h
  * @brief   折叠轴外层角度环测试，通过下板串口操作上板电机。
  */
#ifndef FOLD_ANGLE_TEST_H
#define FOLD_ANGLE_TEST_H                 /*!< 防止重复包含 Fold_Angle_Test.h。 */

#include "stm32f4xx_hal.h"
#include <stdbool.h>

typedef struct
{
  float FoldRad;           /*!< 折叠角度上界，rad。 */
  float RaisedRad;         /*!< 升起角度下界，rad，必须小于 FoldRad。 */
  float Kp;                /*!< 外层角度 P 增益，1/s。 */
  float VelocityLimit;     /*!< 外层输出速度上限，rad/s。 */
  float MotorKd;           /*!< MIT 速度反馈增益。 */
  float PositionTolerance; /*!< 到位误差，rad，到位后仍保持闭环。 */
  float Ki;                /*!< 外层角度积分增益，1/s²。 */
  float IntegralLimit;     /*!< 积分对目标速度的最大贡献，rad/s。 */
} FoldAngle_InitTypeDef;

void FoldAngle_StructInit(FoldAngle_InitTypeDef *config);
HAL_StatusTypeDef FoldAngle_Init(CAN_HandleTypeDef *link, CAN_HandleTypeDef *motorBus,
                                 UART_HandleTypeDef *serial,
                                 const FoldAngle_InitTypeDef *config);
void FoldAngle_Poll(void);
#if defined(RM2027_UPPER_TRANSPORT)
bool FoldAngle_UpperRaised(void);
uint8_t FoldAngle_UpperFeedbackMask(void);
#endif

#endif
