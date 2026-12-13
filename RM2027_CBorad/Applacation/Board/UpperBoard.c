/**
  * @file    UpperBoard.c
  * @brief   上板通信入口，电机执行待各机构实车验证后接入。
  */
#include "UpperBoard.h"
#include "Board_Config.h"
#if RM2027_BOARD_ROLE == RM2027_ROLE_UPPER
#include "Two_Board.h"
#include <stdio.h>

static TwoBoard_HandleTypeDef upperLink;
static TwoBoard_CommandTypeDef upperCommand;

/** @brief 初始化上板的 CAN1 接收与心跳。 */
HAL_StatusTypeDef UpperBoard_Init(CAN_HandleTypeDef *can)
{
  TwoBoard_InitTypeDef config;
  TwoBoard_StructInit(&config);
  config.CAN = can;
  config.Role = TWO_BOARD_UPPER;
  return TwoBoard_Init(&upperLink, &config);
}

/** @brief 接收下板意图并定期输出 UART1 状态，观察阶段不产生电机给定。 */
void UpperBoard_Poll(void)
{
  static char line[192];
  static unsigned length, offset;
  static uint32_t lastReport;
  TwoBoard_Poll(&upperLink);
  bool online = TwoBoard_ReadCommand(&upperLink, &upperCommand);
#if defined(RM2027_FOLD_OBSERVE_TEST) || defined(RM2027_SHOOT_TEST)
  (void)online;
  (void)line;
  (void)length;
  (void)offset;
  (void)lastReport;
  return;
#endif
  if (offset < length)
  {
    if ((USART1->SR & USART_SR_TXE) != 0U) USART1->DR = (uint8_t)line[offset++];
    return;
  }
  uint32_t now = HAL_GetTick();
  if (now - lastReport < 500U) return;
  lastReport = now;
  int count = snprintf(line, sizeof(line),
      "UPPER link=%u rx=%lu tx=%lu enabled=%u source=%u pitch=%d fold=%u friction=%u\r\n",
      (unsigned)online, (unsigned long)upperLink.ReceivedFrames,
      (unsigned long)upperLink.QueuedFrames, (unsigned)upperCommand.Enabled,
      upperCommand.Source, upperCommand.PitchPermille, (unsigned)upperCommand.Fold,
      (unsigned)upperCommand.FrictionEnabled);
  offset = 0U;
  length = count > 0 && (unsigned)count < sizeof(line) ? (unsigned)count : 0U;
}
#endif
