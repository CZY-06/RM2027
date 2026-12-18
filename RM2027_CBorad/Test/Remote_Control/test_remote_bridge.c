/** @file test_remote_bridge.c
  * @brief 验证 D/C 过渡、底盘与云台意图、CAN1 动作帧、失联及急停。
  */
#include "Gimbal_RC_Bridge.h"
#include <assert.h>
#include <stdio.h>

CAN_TypeDef test_can1;
Test_USART_TypeDef test_usart1;
static CAN_HandleTypeDef bus = {.Instance = CAN1};
static uint32_t now;
static uint8_t lastAction, nextSequence;

uint32_t HAL_GetTick(void) { return now; }
uint32_t HAL_CAN_GetTxMailboxesFreeLevel(CAN_HandleTypeDef *can)
{
  assert(can == &bus);
  return 3U;
}
HAL_StatusTypeDef HAL_CAN_AddTxMessage(CAN_HandleTypeDef *can, const CAN_TxHeaderTypeDef *header,
                                       const uint8_t *data, uint32_t *mailbox)
{
  assert(can == &bus && header->StdId == 0x112 && header->DLC == 4U);
  assert(data[0] == 0xA1U && data[1] == nextSequence && (data[1] ^ data[3]) == 0xFFU);
  lastAction = data[2];
  nextSequence++;
  *mailbox = 1U;
  return HAL_OK;
}
static const Lower_ControlTypeDef *Poll(RemoteControlTest_InputTypeDef *input, uint32_t elapsed)
{
  now += elapsed;
  LowerMode_Poll(input);
  const Lower_ControlTypeDef *control = LowerControl_Read();
  GimbalRcBridge_Poll(control);
  return control;
}
int main(void)
{
  RemoteControlTest_InputTypeDef input = {.Receiver = {.Online = true, .Protocol = RC_ET08},
      .SA = 0U, .SB = 2U, .SC = 2U, .SD = 2U};
  GimbalRcBridge_Init(&bus);
  Poll(&input, 10U);
  assert(Poll(&input, 60U)->Ready && lastAction == 1U);
  input.Forward = 0.5f;
  input.Turn = -0.25f;
  input.SD = 0U;
  assert(Poll(&input, 10U)->RaiseRequested && lastAction == 2U);
  input.SD = input.SC = ET08_SWITCH_UNKNOWN;
  const Lower_ControlTypeDef *control = Poll(&input, 250U);
  assert(control->Ready && lastAction == 2U && control->Forward == 0.5f && control->Turn == 0.0f && control->Yaw == 0.0f);
  assert(control->FeedCount == 0U);
  test_usart1.SR = USART_SR_RXNE;
  test_usart1.DR = 'G';
  Poll(&input, 5U);
  test_usart1.SR = 0U;
  assert(LowerMode_Get() == LOWER_ALL && control->Ready);
  input.SB = 0U;
  Poll(&input, 10U);
  assert(control->Spin && control->Turn == 0.0f);
#if defined(RM2027_DISABLE_YAW)
  assert(control->Yaw == 0.0f);
#else
  assert(control->Yaw == input.Turn);
#endif
  LowerControl_SetUpperState(true, true, true);
  input.SD = 0U;
  input.SB = 1U;
  input.SC = 2U;
  control = Poll(&input, 60U);
  control = Poll(&input, 60U);
  assert(control->FrictionRequested && control->FeedCount == 0U);
  uint8_t feedSequence = control->FeedSequence;
  input.SC = 1U;
  control = Poll(&input, 10U);
  assert(control->FeedCount == 0U);
  control = Poll(&input, 60U);
  assert(control->FeedCount == 1U && control->FeedSequence == (uint8_t)(feedSequence + 1U));
  control = Poll(&input, 500U);
  assert(control->FeedCount == 1U && control->FeedSequence == (uint8_t)(feedSequence + 1U));
  input.SC = 0U;
  control = Poll(&input, 10U);
  assert(control->FeedCount == 1U);
  control = Poll(&input, 60U);
  assert(control->FeedCount == 0U && control->FeedSequence == (uint8_t)(feedSequence + 1U));
  input.SB = 0U;
  control = Poll(&input, 10U);
  assert(control->Spin && control->FrictionRequested);
  assert(control->FeedSequence == (uint8_t)(feedSequence + 1U));
  input.SB = 2U;
  control = Poll(&input, 10U);
  assert(!control->FrictionRequested && !control->Spin);
  input.SB = 2U;
  input.SD = 2U;
  assert(!Poll(&input, 10U)->RaiseRequested && lastAction == 1U);
  Lower_ControlTypeDef pending = *control;
  pending.Ready = false;
  now += 99U;
  GimbalRcBridge_Poll(&pending);
  assert(lastAction == 1U);
  now++;
  GimbalRcBridge_Poll(&pending);
  assert(lastAction == 0U);
  Poll(&input, 10U);
  assert(lastAction == 1U);
  input.Receiver.Online = false;
  assert(!Poll(&input, 1U)->Ready && lastAction == 0U);
  input.Forward = input.Turn = 0.0f;
  input.Receiver.Online = true;
  Poll(&input, 10U);
  assert(Poll(&input, 60U)->Ready && lastAction == 1U);
  test_usart1.SR = USART_SR_RXNE;
  test_usart1.DR = '!';
  assert(Poll(&input, 1U)->Stop && lastAction == 0U);
  puts("Remote bridge: D transition, concurrent inputs, grace, link loss and immediate stop passed.");
  return 0;
}
