/**
  * @file    Upper_Transport.c
  * @brief   在折叠上板应用中并入摩擦轮请求、真实状态回传和观测帧。
  */
#include "Upper_Transport.h"
#include "Board_Config.h"
#if RM2027_BOARD_ROLE == RM2027_ROLE_UPPER
#include "Two_Board.h"
#include "Fold_Angle_Test.h"
#include "Shoot/Friction_Wheels.h"

#define UPPER_TRANSPORT_REPORT_MS 100U /*!< 摩擦轮遥测周期，ms。 */

static TwoBoard_HandleTypeDef transportLink;
static uint32_t telemetryTick;

HAL_StatusTypeDef UpperTransport_Init(CAN_HandleTypeDef *link, CAN_HandleTypeDef *motorBus)
{
  if (link == NULL || motorBus == NULL || link->Instance != CAN1 || motorBus->Instance != CAN2)
  {
    return HAL_ERROR;
  }
  if (!Friction_Init(motorBus) || Friction_ConfigureFilter(motorBus) != HAL_OK)
  {
    return HAL_ERROR;
  }
  TwoBoard_InitTypeDef config;
  TwoBoard_StructInit(&config);
  config.CAN = link;
  config.Role = TWO_BOARD_UPPER;
  telemetryTick = HAL_GetTick();
  return TwoBoard_Attach(&transportLink, &config);
}

bool UpperTransport_Receive(const CAN_RxHeaderTypeDef *header, const uint8_t data[8])
{
  return TwoBoard_ReceiveFrame(&transportLink, header, data);
}

static void SendTelemetry(uint32_t now)
{
  if ((uint32_t)(now - telemetryTick) < UPPER_TRANSPORT_REPORT_MS ||
      HAL_CAN_GetTxMailboxesFreeLevel(transportLink.Init.CAN) == 0U)
  {
    return;
  }
  const Friction_WheelState *right = Friction_GetWheel(FRICTION_WHEEL_RIGHT);
  const Friction_WheelState *left = Friction_GetWheel(FRICTION_WHEEL_LEFT);
  int16_t values[4] = {0, 0, 0, 0};
  uint32_t irq = __get_PRIMASK();
  __disable_irq();
  if (right != NULL)
  {
    values[0] = right->RawRPM;
    values[2] = right->CurrentRaw;
  }
  if (left != NULL)
  {
    values[1] = left->RawRPM;
    values[3] = left->CurrentRaw;
  }
  __set_PRIMASK(irq);
  uint8_t data[8] = {0};
  for (unsigned i = 0U; i < 4U; ++i)
  {
    data[2U * i] = (uint8_t)((uint16_t)values[i] & 0xFFU);
    data[2U * i + 1U] = (uint8_t)((uint16_t)values[i] >> 8);
  }
  CAN_TxHeaderTypeDef header = {
    .StdId = TWO_BOARD_FRICTION_TELEMETRY_ID,
    .IDE = CAN_ID_STD,
    .RTR = CAN_RTR_DATA,
    .DLC = 8U
  };
  uint32_t mailbox;
  if (HAL_CAN_AddTxMessage(transportLink.Init.CAN, &header, data, &mailbox) == HAL_OK)
  {
    telemetryTick = now;
  }
}

void UpperTransport_Poll(void)
{
  if (transportLink.Init.CAN == NULL)
  {
    return;
  }
  uint32_t now = HAL_GetTick();
  bool raised = FoldAngle_UpperRaised();
  TwoBoard_CommandTypeDef command;
  bool online = TwoBoard_ReadCommand(&transportLink, &command);
  bool frictionEnable = online && command.Enabled && command.Source == 1U &&
      command.FrictionEnabled && command.Fold == TWO_BOARD_FOLD_UP && raised;
  Friction_Poll(now, frictionEnable);
  TwoBoard_StatusTypeDef status = {
    .Raised = raised,
    .FrictionReady = frictionEnable && raised && Friction_IsReady(),
    .MotorMask = 0U
  };
  uint8_t mask = FoldAngle_UpperFeedbackMask() & 3U;
  uint8_t frictionMask = Friction_FeedbackMask();
  if ((frictionMask & 1U) != 0U) mask |= 4U;
  if ((frictionMask & 2U) != 0U) mask |= 8U;
  status.MotorMask = mask;
  (void)TwoBoard_SetStatus(&transportLink, &status);
  TwoBoard_Poll(&transportLink);
  SendTelemetry(now);
}
#endif
