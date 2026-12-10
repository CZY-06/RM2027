/**
  * @file    gimbal_test.c
  * @brief   折叠 DM-J4310-2EC 的失能状态位置观察测试。
  */
#include "gimbal_test.h"
#include "Board_Config.h"
#include <math.h>
#include <stdio.h>

#define FOLD_MOTOR_CAN_ID       1U
#define FOLD_MOTOR_MASTER_ID    7U
#define PITCH_MOTOR_MASTER_ID   8U
#define FEEDBACK_TIMEOUT_MS   100U
#define QUERY_PERIOD_MS        20U
#define REPORT_PERIOD_MS      200U
#define PI_F 3.14159265358979323846f

volatile Gimbal_FoldFeedbackTypeDef gimbal_fold_feedback;

static CAN_HandleTypeDef *testCAN;
static UART_HandleTypeDef *testUART;
static uint32_t lastQueryTick;
static uint32_t lastReportTick;
#if RM2027_BOARD_ROLE == RM2027_ROLE_UPPER
static uint16_t previousRaw;
static uint8_t haveBaseline;
#endif
static char reportLine[160];

/** @brief 发送零速度查询帧以请求反馈，不发送使能帧或非零给定。 */
static HAL_StatusTypeDef RequestFeedback(void)
{
  CAN_TxHeaderTypeDef header = {0};
  uint8_t data[4] = {0U, 0U, 0U, 0U};
  uint32_t mailbox;

  header.StdId = 0x200U + FOLD_MOTOR_CAN_ID;
  header.IDE = CAN_ID_STD;
  header.RTR = CAN_RTR_DATA;
  header.DLC = 4U;
  if (HAL_CAN_GetTxMailboxesFreeLevel(testCAN) == 0U)
  {
    return HAL_BUSY;
  }
  return HAL_CAN_AddTxMessage(testCAN, &header, data, &mailbox);
}

HAL_StatusTypeDef Gimbal_TestInit(CAN_HandleTypeDef *can, UART_HandleTypeDef *uart)
{
  if (can == NULL || uart == NULL || testCAN != NULL)
  {
    return HAL_ERROR;
  }

  /* CAN2 的反馈列表只接收本测试所需的折叠与 Pitch Master ID。 */
  CAN_FilterTypeDef filter = {0};
  filter.FilterBank = 14U;
  filter.SlaveStartFilterBank = 14U;
  filter.FilterMode = CAN_FILTERMODE_IDLIST;
  filter.FilterScale = CAN_FILTERSCALE_16BIT;
  filter.FilterFIFOAssignment = CAN_FILTER_FIFO0;
  filter.FilterActivation = ENABLE;
  filter.FilterIdHigh = FOLD_MOTOR_MASTER_ID << 5;
  filter.FilterIdLow = PITCH_MOTOR_MASTER_ID << 5;
  filter.FilterMaskIdHigh = FOLD_MOTOR_MASTER_ID << 5;
  filter.FilterMaskIdLow = PITCH_MOTOR_MASTER_ID << 5;
  if (HAL_CAN_ConfigFilter(can, &filter) != HAL_OK)
  {
    return HAL_ERROR;
  }

  testCAN = can;
  testUART = uart;
  if (HAL_CAN_Start(can) != HAL_OK ||
      HAL_CAN_ActivateNotification(can, CAN_IT_RX_FIFO0_MSG_PENDING) != HAL_OK)
  {
    testCAN = NULL;
    testUART = NULL;
    return HAL_ERROR;
  }
  return HAL_OK;
}

/** @brief 更新 DM4310 反馈，记录单圈位置和本次上电后的连续相对行程。 */
#if RM2027_BOARD_ROLE == RM2027_ROLE_UPPER
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *can)
{
  if (can != testCAN)
  {
    return;
  }

  CAN_RxHeaderTypeDef header;
  uint8_t data[8];
  while (HAL_CAN_GetRxFifoFillLevel(can, CAN_RX_FIFO0) != 0U)
  {
    if (HAL_CAN_GetRxMessage(can, CAN_RX_FIFO0, &header, data) != HAL_OK)
    {
      break;
    }
    if (header.IDE != CAN_ID_STD || header.RTR != CAN_RTR_DATA ||
        header.DLC != 8U || header.StdId != FOLD_MOTOR_MASTER_ID ||
        (data[0] & 0x0FU) != FOLD_MOTOR_CAN_ID)
    {
      continue;
    }

    uint16_t raw = ((uint16_t)data[1] << 8) | data[2];
    uint32_t now = HAL_GetTick();
    gimbal_fold_feedback.State = data[0] >> 4;
    gimbal_fold_feedback.PositionRaw = raw;
    gimbal_fold_feedback.PositionRad = ((float)raw / 65535.0f) * (2.0f * PI_F) - PI_F;
    gimbal_fold_feedback.LastTick = now;
    gimbal_fold_feedback.Frames++;

    if (!haveBaseline)
    {
      previousRaw = raw;
      haveBaseline = 1U;
      gimbal_fold_feedback.TravelFromStart = 0.0f;
      gimbal_fold_feedback.MinTravel = 0.0f;
      gimbal_fold_feedback.MaxTravel = 0.0f;
    }
    else
    {
      int32_t difference = (int32_t)raw - previousRaw;
      if (difference > 32767) difference -= 65536;
      if (difference < -32768) difference += 65536;
      gimbal_fold_feedback.TravelFromStart += (float)difference * (2.0f * PI_F / 65536.0f);
      previousRaw = raw;
      if (gimbal_fold_feedback.TravelFromStart < gimbal_fold_feedback.MinTravel)
      {
        gimbal_fold_feedback.MinTravel = gimbal_fold_feedback.TravelFromStart;
      }
      if (gimbal_fold_feedback.TravelFromStart > gimbal_fold_feedback.MaxTravel)
      {
        gimbal_fold_feedback.MaxTravel = gimbal_fold_feedback.TravelFromStart;
      }
    }
  }
}
#endif

/** @brief 请求反馈并通过 UART1 输出当前角度与手动检查行程。 */
void Gimbal_TestPoll(void)
{
  if (testCAN == NULL || testUART == NULL)
  {
    return;
  }

  uint32_t now = HAL_GetTick();
  if (now - lastQueryTick >= QUERY_PERIOD_MS)
  {
    lastQueryTick = now;
    (void)RequestFeedback();
  }

  gimbal_fold_feedback.Online =
      (gimbal_fold_feedback.Frames != 0U) &&
      (now - gimbal_fold_feedback.LastTick <= FEEDBACK_TIMEOUT_MS);

  if (now - lastReportTick < REPORT_PERIOD_MS)
  {
    return;
  }
  lastReportTick = now;

  int length = snprintf(reportLine, sizeof(reportLine),
      "FOLD online=%u state=%u raw=%u angle_rad=%.3f travel_rad=%.3f range=[%.3f,%.3f] frames=%lu\r\n",
      (unsigned)gimbal_fold_feedback.Online,
      (unsigned)gimbal_fold_feedback.State,
      (unsigned)gimbal_fold_feedback.PositionRaw,
      (double)gimbal_fold_feedback.PositionRad,
      (double)gimbal_fold_feedback.TravelFromStart,
      (double)gimbal_fold_feedback.MinTravel,
      (double)gimbal_fold_feedback.MaxTravel,
      (unsigned long)gimbal_fold_feedback.Frames);
  if (length > 0 && (size_t)length < sizeof(reportLine))
  {
    (void)HAL_UART_Transmit(testUART, (uint8_t *)reportLine, (uint16_t)length, 10U);
  }
}
