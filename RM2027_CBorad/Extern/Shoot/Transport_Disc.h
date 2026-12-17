/**
  * @file    Transport_Disc.h
  * @brief   下板 M2006 运输拨盘定量执行入口。
  */
#ifndef DISC_TEST_H
#define DISC_TEST_H                       /*!< 防止重复包含 Transport_Disc.h。 */

#include "stm32f4xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct
{
  uint8_t State;          /*!< 0 空闲，1 转动中。 */
  uint8_t PendingBalls;   /*!< 本事件剩余待推进球数。 */
  uint8_t Fault;          /*!< 最近一次故障：1 超时，2 反馈丢失，4 电机错误。 */
  int32_t PositionCounts; /*!< 转子累计角度 counts。 */
  float TargetCounts;     /*!< 当前目标转子角度 counts。 */
  int16_t RotorRPM;       /*!< 转子反馈 rpm。 */
  int16_t CurrentRaw;     /*!< 反馈电流原始值。 */
  int16_t Command;        /*!< 最近下发的 C610 电流给定。 */
  uint32_t FeedSequence;  /*!< 已消费的最新吐球事件序号。 */
} Disc_StatusTypeDef;

HAL_StatusTypeDef Disc_TestInit(CAN_HandleTypeDef *can);
void Disc_TestPoll(void);
void Disc_Stop(void);
void Disc_ParseFeedback(const CAN_RxHeaderTypeDef *header, const uint8_t data[8]);
void Disc_GetStatus(Disc_StatusTypeDef *status);

#endif /* DISC_TEST_H */
