/**
  * @file    CAN_Tx.h
  * @brief   CAN2 测试模块共用的发送完成记录。
  */
#ifndef CAN_TEST_TX_H
#define CAN_TEST_TX_H                     /*!< 防止重复包含 CAN_Tx.h。 */

#include "stm32f4xx_hal.h"

typedef struct
{
  uint32_t Flags;    /*!< 邮箱完成标志，使用 CAN_TSR_TXOK0 等第一个邮箱的位定义。 */
  uint8_t Pending;   /*!< 1 表示当前帧仍在发送或等待中止完成。 */
} TestCAN_TxTypeDef;

void TestCAN_TxPoll(void);
HAL_StatusTypeDef TestCAN_Send(CAN_HandleTypeDef *can, const CAN_TxHeaderTypeDef *header,
                               const uint8_t data[8], TestCAN_TxTypeDef *request);
void TestCAN_Abort(TestCAN_TxTypeDef *request);

#endif /* CAN_TEST_TX_H */
