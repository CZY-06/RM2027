/**
  * @file    LowerBoard.c
  * @brief   下板 CAN2 资源、运行模式与应用轮询入口。
  */
#include "LowerBoard.h"
#include "Board_Config.h"
#if RM2027_BOARD_ROLE == RM2027_ROLE_LOWER
#include "Classic/Classic_App.h"
#include "Gimbal/Gimbal_App.h"
#include "Shoot/Shoot_App.h"
#include "Classic/Chassis_Wheels.h"
#include "Gimbal/Yaw_Axis.h"
#include "Shoot/Transport_Disc.h"
#include "OperatingMode.h"
#include "usart.h"

static CAN_HandleTypeDef *bus;

/** @brief 三个模块先绑定句柄并配置各自的过滤器，最后统一启动 CAN2。 */
HAL_StatusTypeDef LowerBoard_Init(CAN_HandleTypeDef *can)
{
  if (bus != NULL || can == NULL || ClassicApp_Init(can) != HAL_OK ||
      GimbalApp_Init(can, &huart1) != HAL_OK || ShootApp_Init(can) != HAL_OK)
  {
    return HAL_ERROR;
  }
  bus = can;
  if (HAL_CAN_Start(can) != HAL_OK ||
      HAL_CAN_ActivateNotification(can, CAN_IT_RX_FIFO0_MSG_PENDING) != HAL_OK)
  {
    (void)HAL_CAN_Stop(can);
    bus = NULL;
    return HAL_ERROR;
  }
  return HAL_OK;
}

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *can)
{
  CAN_RxHeaderTypeDef header;
  uint8_t data[8];
  while (can == bus && HAL_CAN_GetRxFifoFillLevel(can, CAN_RX_FIFO0) != 0U)
  {
    if (HAL_CAN_GetRxMessage(can, CAN_RX_FIFO0, &header, data) != HAL_OK) break;
    if (header.IDE != CAN_ID_STD || header.RTR != CAN_RTR_DATA || header.DLC != 8U) continue;
    Classic_ParseFeedback(&header, data);
    Disc_ParseFeedback(&header, data);
    Gimbal_YawParseFeedback(can, &header, data);
  }
}

void LowerBoard_Poll(void)
{
  RemoteControlTest_InputTypeDef input;
  RemoteControlTest_Poll();
  (void)RemoteControlTest_Read(&input);
  LowerMode_Poll(&input);
  ClassicApp_Poll();
  bool override = ClassicApp_KeyboardOverride();
  GimbalApp_Poll(override || !LowerMode_Allows(LOWER_YAW));
  ShootApp_Poll();
  ClassicApp_Report();
}
#endif
