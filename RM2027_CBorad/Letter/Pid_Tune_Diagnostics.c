/**
  * @file    Pid_Tune_Diagnostics.c
  * @brief   50 ms 周期输出四轮与航向 PID 调参所需字段，仅专用环境编译。
  */
#include "Pid_Tune_Diagnostics.h"
#include "Board_Config.h"

#if defined(RM2027_HEADING_TUNE) && RM2027_BOARD_ROLE == RM2027_ROLE_LOWER
#include "Classic/Chassis_Wheels.h"
#include "Remote_Control/OperatingMode.h"
#include "Remote_Control_test.h"
#include <stdio.h>

#define TUNE_PERIOD_MS 50U                /*!< 高频遥测周期，ms。 */
#define TUNE_LINE_SIZE 640U               /*!< 单行缓冲区大小。 */

static char line[TUNE_LINE_SIZE];
static unsigned length;
static unsigned position;
static uint32_t previous;

void PidTuneDiagnostics_Poll(void)
{
  if (position < length)
  {
    if ((USART1->SR & USART_SR_TXE) != 0U)
    {
      USART1->DR = (uint8_t)line[position++];
    }
    return;
  }
  uint32_t now = HAL_GetTick();
  if (now - previous < TUNE_PERIOD_MS)
  {
    return;
  }
  previous = now;
  RemoteControlTest_InputTypeDef input;
  (void)RemoteControlTest_Read(&input);
  const RC_StateTypeDef rc = input.Receiver;
  int lx = rc.Protocol == RC_ET08 ? rc.Input.ET08.LeftX : rc.Input.DT7.LeftX;
  int ly = rc.Protocol == RC_ET08 ? rc.Input.ET08.LeftY : rc.Input.DT7.LeftY;
  int rx = rc.Protocol == RC_ET08 ? rc.Input.ET08.RightX : rc.Input.DT7.RightX;
  int n = snprintf(line, sizeof(line),
      "TUNE t=%lu LX=%d LY=%d RX=%d src=%u rdy=%u stop=%u br=%u imu=%u fb=%u flt=%lu rec=%lu "
      "hdg=%.4f thdg=%.4f yaw=%.4f tyaw=%.4f cyaw=%.4f int=%.4f "
      "tgt=[%d,%d,%d,%d] rpm=[%d,%d,%d,%d] cmd=[%d,%d,%d,%d] ifb=[%d,%d,%d,%d] "
      "ilim=[%lu,%lu,%lu,%lu] sc=%.3f sat=%u\r\n",
      (unsigned long)now, lx, ly, rx,
      (unsigned)classic_status.Source, (unsigned)LowerControl_Read()->Ready,
      (unsigned)LowerControl_Read()->Stop, (unsigned)classic_status.HeadingBranch,
      (unsigned)classic_status.ImuReady, (unsigned)classic_status.ImuFallback,
      (unsigned long)classic_status.HeadingFaults, (unsigned long)classic_status.HeadingRecaptures,
      (double)classic_status.ImuHeadingRad, (double)classic_status.TargetHeadingRad,
      (double)classic_status.YawRateRadps, (double)classic_status.TargetYawRateRadps,
      (double)classic_status.CommandYawRateRadps, (double)classic_status.IntentYawRadps,
      (int)classic_status.TargetRPM[0], (int)classic_status.TargetRPM[1],
      (int)classic_status.TargetRPM[2], (int)classic_status.TargetRPM[3],
      classic_status.Feedback[0].RotorRPM, classic_status.Feedback[1].RotorRPM,
      classic_status.Feedback[2].RotorRPM, classic_status.Feedback[3].RotorRPM,
      classic_status.QueuedCurrent[0], classic_status.QueuedCurrent[1],
      classic_status.QueuedCurrent[2], classic_status.QueuedCurrent[3],
      classic_status.Feedback[0].CurrentRaw, classic_status.Feedback[1].CurrentRaw,
      classic_status.Feedback[2].CurrentRaw, classic_status.Feedback[3].CurrentRaw,
      (unsigned long)classic_status.CurrentLimitHits[0],
      (unsigned long)classic_status.CurrentLimitHits[1],
      (unsigned long)classic_status.CurrentLimitHits[2],
      (unsigned long)classic_status.CurrentLimitHits[3],
      (double)classic_status.TargetScale, (unsigned)classic_status.TargetSaturated);
  if (n > 0 && (size_t)n < sizeof(line))
  {
    length = (unsigned)n;
    position = 0U;
  }
}
#else
/* 其他构建使用原串口诊断入口。 */
#endif
