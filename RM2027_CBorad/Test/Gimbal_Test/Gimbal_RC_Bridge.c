/**
  * @file    Gimbal_RC_Bridge.c
  * @brief   遥控器下板把升起/折叠意图转发给上板 Fold_Angle_Test。
  */
#include "Gimbal_RC_Bridge.h"

#define GIMBAL_RC_COMMAND_ID 0x112U       /*!< CAN1 下板至上板的折叠动作命令 ID。 */
#define GIMBAL_RC_PERIOD_MS 10U           /*!< 周期命令的最短间隔（ms）。 */
#define GIMBAL_RC_GRACE_MS 100U           /*!< 输入短时未就绪时延续上一动作的时限（ms）。 */

static CAN_HandleTypeDef *linkBus;
static uint8_t sequence;
static uint32_t lastTxTick;
static uint8_t heldAction;
static uint32_t lastReadyTick;
static uint8_t lastSentAction;

/** @brief 绑定下板 CAN1，初始化为停止。 */
void GimbalRcBridge_Init(CAN_HandleTypeDef *link)
{
  linkBus = link;
  sequence = 0U;
  lastTxTick = 0U;
  heldAction = 0U;
  lastReadyTick = 0U;
  lastSentAction = 0U;
}

/** @brief 周期转发 D 的动作意图。急停或失去控制来源时优先发送停止。 */
void GimbalRcBridge_Poll(const Lower_ControlTypeDef *control)
{
  if (linkBus == NULL || control == NULL) return;
  uint32_t now = HAL_GetTick();
  if (control->Stop || control->Source == CONTROL_OFF)
  {
    heldAction = 0U;
  }
  else if (control->Ready)
  {
    heldAction = control->RaiseRequested ? 2U : 1U;
    lastReadyTick = now;
  }
  else if (now - lastReadyTick >= GIMBAL_RC_GRACE_MS)
  {
    heldAction = 0U;
  }
  uint8_t action = heldAction;
  bool urgentStop = action == 0U && lastSentAction != 0U;
  if (!urgentStop && now - lastTxTick < GIMBAL_RC_PERIOD_MS) return;
  if (HAL_CAN_GetTxMailboxesFreeLevel(linkBus) == 0U) return;
  uint8_t data[4] = {0xA1U, sequence, action, (uint8_t)~sequence};
  CAN_TxHeaderTypeDef header = {
    .StdId = GIMBAL_RC_COMMAND_ID, .IDE = CAN_ID_STD,
    .RTR = CAN_RTR_DATA, .DLC = 4U
  };
  uint32_t mailbox;
  if (HAL_CAN_AddTxMessage(linkBus, &header, data, &mailbox) == HAL_OK)
  {
    sequence++;
    lastTxTick = now;
    lastSentAction = action;
  }
}
