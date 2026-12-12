/**
  * @file    can_test_tx.c
  * @brief   轮询保存 CAN2 发送结果，供底盘和 Yaw 测试共享邮箱。
  */
#include "can_test_tx.h"

static CAN_HandleTypeDef *activeCAN;
static TestCAN_TxTypeDef *activeRequest;
static uint32_t activeMailbox;

/** @brief 在邮箱复用前保存发送结果，每次只保留一帧在硬件中发送。 */
void TestCAN_TxPoll(void)
{
  if (activeRequest == NULL || HAL_CAN_IsTxMessagePending(activeCAN, activeMailbox))
  {
    return;
  }
  uint32_t shift = 8U * POSITION_VAL(activeMailbox);
  activeRequest->Flags = (activeCAN->Instance->TSR >> shift) & 0x0FU;
  activeRequest->Pending = 0U;
  activeCAN->Instance->TSR = CAN_TSR_RQCP0 << shift;
  activeRequest = NULL;
}

/** @brief HAL_BUSY 表示其他模块正在发送，调用者保留请求并在后续轮询重试。 */
HAL_StatusTypeDef TestCAN_Send(CAN_HandleTypeDef *can, const CAN_TxHeaderTypeDef *header,
                               const uint8_t data[8], TestCAN_TxTypeDef *request)
{
  if (can == NULL || header == NULL || data == NULL || request == NULL)
  {
    return HAL_ERROR;
  }
  TestCAN_TxPoll();
  if (activeRequest != NULL || HAL_CAN_GetTxMailboxesFreeLevel(can) != 3U)
  {
    return HAL_BUSY;
  }
  HAL_StatusTypeDef result = HAL_CAN_AddTxMessage(can, header, data, &activeMailbox);
  if (result == HAL_OK)
  {
    request->Flags = 0U;
    request->Pending = 1U;
    activeCAN = can;
    activeRequest = request;
  }
  return result;
}

/** @brief 只中止调用模块自己的当前帧，完成状态由后续轮询回收。 */
void TestCAN_Abort(TestCAN_TxTypeDef *request)
{
  TestCAN_TxPoll();
  if (activeRequest == request && activeRequest != NULL)
  {
    (void)HAL_CAN_AbortTxRequest(activeCAN, activeMailbox);
  }
}
