/**
  * @file    Transport_Disc.h
  * @brief   M2006 运输拨盘单电机测试。
  */
#ifndef DISC_TEST_H
#define DISC_TEST_H                       /*!< 防止重复包含 Transport_Disc.h。 */

#include "stm32f4xx_hal.h"

HAL_StatusTypeDef Disc_TestInit(CAN_HandleTypeDef *can);
void Disc_TestPoll(void);
void Disc_Stop(void);
void Disc_ParseFeedback(const CAN_RxHeaderTypeDef *header, const uint8_t data[8]);

#endif /* DISC_TEST_H */
