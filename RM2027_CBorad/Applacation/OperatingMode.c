/**
  * @file    OperatingMode.c
  * @brief   远程控制输入选择、单测选择、键盘超时和底盘轴分配。
  */
#include "OperatingMode.h"
#include <string.h>

static Lower_ModeTypeDef mode = LOWER_ALL;
static Lower_ControlTypeDef control;
static uint32_t lastKeyTick, changeTick;
static bool wheelRequest, leftReleased, rightReleased;

const Lower_ControlTypeDef *LowerControl_Read(void) { return &control; }
Lower_ModeTypeDef LowerMode_Get(void) { return mode; }

void LowerControl_CancelKey(void)
{
  control.Key = 0U;
  control.WaitKey = true;
  wheelRequest = false;
}

bool LowerControl_TakeWheelTest(void)
{
  bool requested = wheelRequest;
  wheelRequest = false;
  return requested && control.Ready && control.Source == CONTROL_KEYBOARD;
}

bool LowerMode_Allows(Lower_ModeTypeDef module)
{
  return control.Ready && !control.Stop && (mode == LOWER_ALL || mode == module);
}

/* 切换来源或单测时丢弃之前的输入，至少跨过一个电机控制周期再接管。 */
static void ReleaseControl(uint32_t now)
{
  control.Ready = false;
  LowerControl_CancelKey();
  leftReleased = rightReleased = false;
  changeTick = now;
}

static void PollKeyboard(uint32_t now)
{
  uint32_t status = USART1->SR;
  if (!(status & (USART_SR_RXNE | USART_SR_ORE | USART_SR_FE | USART_SR_NE))) return;
  uint8_t key = (uint8_t)USART1->DR;
  control.LastKey = key;
  control.KeyCount++;
  if (status & (USART_SR_ORE | USART_SR_FE | USART_SR_NE))
  {
    control.KeyErrors++;
    LowerControl_CancelKey();
    return;
  }
  if (key == '!')
  {
    control.Stop = true;
    ReleaseControl(now);
    return;
  }
  if (key == 'x')
  {
    control.Stop = false;
    control.Key = 0U;
    control.WaitKey = false;
    wheelRequest = false;
    return;
  }
  if (control.Source == CONTROL_OFF || control.Stop) return;
  Lower_ModeTypeDef next = mode;
  switch (key)
  {
    case 'A': next = LOWER_ALL; break;
    case 'C': next = LOWER_CHASSIS; break;
    case 'G': next = LOWER_YAW; break;
    case 'D': next = LOWER_DISC; break;
    default: break;
  }
  if (next != mode)
  {
    mode = next;
    ReleaseControl(now);
    return;
  }
  if (control.Source != CONTROL_KEYBOARD || !LowerMode_Allows(LOWER_CHASSIS) || control.WaitKey) return;
  if (key == '1' && control.Key == 0U) wheelRequest = true;
  if (key != 0U && strchr("wsadqe", key) != NULL)
  {
    control.Key = key;
    lastKeyTick = now;
  }
}

/** @brief 一次轮询产生三模块共用的控制权限和底盘速度比例。 */
void LowerMode_Poll(const RemoteControlTest_InputTypeDef *input)
{
  uint32_t now = HAL_GetTick();
  Control_SourceTypeDef source = CONTROL_OFF;
  if (input->Receiver.Online && input->Receiver.Protocol == RC_ET08 &&
      input->SB <= 2U && input->SC <= 2U && input->SD <= 2U)
  {
    if (input->SA == 0U) source = CONTROL_RADIO;
    if (input->SA == 1U) source = CONTROL_KEYBOARD;
  }
  if (source != control.Source)
  {
    control.Source = source;
    ReleaseControl(now);
  }
  PollKeyboard(now);
  if (control.Key && now - lastKeyTick >= 150U) LowerControl_CancelKey();
  bool centred = input->Forward == 0.0f && input->Left == 0.0f && input->Turn == 0.0f;
  if (source != CONTROL_OFF && !control.Stop && now - changeTick >= 50U &&
      ((source == CONTROL_RADIO && centred) || (source == CONTROL_KEYBOARD && !control.WaitKey)))
  {
    control.Ready = true;
  }

  control.Forward = control.Left = control.Turn = 0.0f;
  control.Spin = false;
  if (!LowerMode_Allows(LOWER_CHASSIS)) return;
  if (source == CONTROL_KEYBOARD)
  {
    control.Forward = (control.Key == 'w') - (control.Key == 's');
    control.Left = (control.Key == 'a') - (control.Key == 'd');
    control.Turn = (control.Key == 'q') - (control.Key == 'e');
    return;
  }

  /* B 中位独占右杆；C 中位独占整个左杆。切回底盘时须对应摇杆回中。 */
  if (input->SB == 1U) rightReleased = false;
  else if (input->Turn == 0.0f) rightReleased = true;
  if (input->SC == 1U) leftReleased = false;
  else if (input->Forward == 0.0f && input->Left == 0.0f) leftReleased = true;
  if (leftReleased)
  {
    control.Forward = input->Forward;
    control.Left = input->Left;
  }
  control.Spin = input->SC == 0U;
  if (control.Spin) control.Turn = 1.0f;
  else if (rightReleased) control.Turn = input->Turn;
}
