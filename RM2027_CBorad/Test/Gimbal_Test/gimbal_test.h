/**
  * @file    gimbal_test.h
  * @brief   上层 C 板折叠电机只读角度检查。
  */
#ifndef GIMBAL_TEST_H
#define GIMBAL_TEST_H

#include "stm32f4xx_hal.h"

typedef struct
{
  uint8_t Online;          /*!< 最近 100 ms 内收到有效反馈。 */
  uint8_t State;           /*!< DM4310 状态码，0 表示失能，1 表示使能。 */
  uint16_t PositionRaw;    /*!< 输出轴绝对位置原始值。 */
  float PositionRad;       /*!< 按单圈绝对位置映射得到的角度，范围约为 [-pi, pi]。 */
  float TravelFromStart;   /*!< 从本次上电首次读数开始的展开角度变化。 */
  float MinTravel;         /*!< 本次手动检查记录到的最小相对角度。 */
  float MaxTravel;         /*!< 本次手动检查记录到的最大相对角度。 */
  uint32_t LastTick;       /*!< 最近反馈到达时间。 */
  uint32_t Frames;         /*!< 有效反馈帧计数。 */
} Gimbal_FoldFeedbackTypeDef;

extern volatile Gimbal_FoldFeedbackTypeDef gimbal_fold_feedback;

HAL_StatusTypeDef Gimbal_TestInit(CAN_HandleTypeDef *can, UART_HandleTypeDef *uart);
void Gimbal_TestPoll(void);

#endif /* GIMBAL_TEST_H */
