/**
  * @file    Classic_Diagnostics.c
  * @brief   常规底盘固件的 UART1 文本诊断。
  */
#include "Classic/Chassis_Wheels.h"
#include "Remote_Control_test.h"
#include "Remote_Control/OperatingMode.h"
#include "Gimbal/Yaw_Axis.h"
#include "Board_Config.h"
#include "Board/LowerBoard.h"
#include "Shoot/Transport_Disc.h"
#include "can.h"
#include <stdio.h>

#if RM2027_BOARD_ROLE == RM2027_ROLE_LOWER && !CLASSIC_VOFA_ENABLED
/** @brief 每 500 ms 采样底盘 状态，通过 UART1 非阻塞输出文本。 */
void ClassicDiagnostics_Poll(void)
{
  static uint32_t previous;
  static char line[2304];
  static unsigned length, pos;
  if (pos < length)
  {
    if (USART1->SR & USART_SR_TXE) USART1->DR = (uint8_t)line[pos++];
    return;
  }
  uint32_t now = HAL_GetTick();
  if (now - previous < 500U) return;
  previous = now;
  RemoteControlTest_InputTypeDef input;
  bool online = RemoteControlTest_Read(&input);
  const RC_StateTypeDef rc = input.Receiver;
  int lx = rc.Protocol == RC_ET08 ? rc.Input.ET08.LeftX : rc.Input.DT7.LeftX;
  int ly = rc.Protocol == RC_ET08 ? rc.Input.ET08.LeftY : rc.Input.DT7.LeftY;
  int rx = rc.Protocol == RC_ET08 ? rc.Input.ET08.RightX : rc.Input.DT7.RightX;
  int count = snprintf(line, sizeof(line),
      "%s online=%u good=%lu bad=%lu uartErr=%lu lost=%lu fs=%u "
      "LX=%d LY=%d RX=%d CAN=0x%02X armed=%u src=%u brake=%u vx_mm_s=%d "
      "key=%u rxKey=%u keyWait=%u stop=%u keyRx=%lu keyErr=%lu "
      "age_ms=%lu disarm=%lu why=0x%02X queued=%lu txFail=%lu "
      "txOK=%lu arbLost=%lu busErr=%lu targetRPM=[%d,%d,%d,%d] "
      "cmd=[%d,%d,%d,%d] rpm=[%d,%d,%d,%d] iFb=[%d,%d,%d,%d] "
      "iLim=[%lu,%lu,%lu,%lu]\r\n",
      rc.Protocol == RC_ET08 ? "ET08" : "DT7", (unsigned)online,
      (unsigned long)rc.GoodFrames, (unsigned long)rc.BadFrames,
      (unsigned long)rc.UartErrors, (unsigned long)rc.LostFrames,
      (unsigned)rc.Failsafe, lx, ly, rx, (unsigned)classic_status.OnlineMask,
      (unsigned)classic_status.RemoteArmed, (unsigned)classic_status.Source, (unsigned)classic_status.Braking,
      (int)(classic_status.ForwardMps * 1000.0f),
      (unsigned)classic_status.KeyboardKey, (unsigned)classic_status.KeyboardLastRx,
      (unsigned)classic_status.KeyboardWaitingForRelease, (unsigned)classic_status.Stopping,
      (unsigned long)classic_status.KeyboardRxCount, (unsigned long)classic_status.KeyboardRxErrors,
      (unsigned long)(HAL_GetTick() - rc.LastGoodTick),
      (unsigned long)classic_status.RemoteDisarms, (unsigned)classic_status.LastDisarm,
      (unsigned long)classic_status.TxQueued, (unsigned long)classic_status.TxFailed,
      (unsigned long)classic_status.TxOK, (unsigned long)classic_status.TxArbitrationLost,
      (unsigned long)classic_status.TxBusError,
      (int)classic_status.TargetRPM[0], (int)classic_status.TargetRPM[1],
      (int)classic_status.TargetRPM[2], (int)classic_status.TargetRPM[3],
      classic_status.QueuedCurrent[0], classic_status.QueuedCurrent[1],
      classic_status.QueuedCurrent[2], classic_status.QueuedCurrent[3],
      classic_status.Feedback[0].RotorRPM, classic_status.Feedback[1].RotorRPM,
      classic_status.Feedback[2].RotorRPM, classic_status.Feedback[3].RotorRPM,
      classic_status.Feedback[0].CurrentRaw, classic_status.Feedback[1].CurrentRaw,
      classic_status.Feedback[2].CurrentRaw, classic_status.Feedback[3].CurrentRaw,
      (unsigned long)classic_status.CurrentLimitHits[0],
      (unsigned long)classic_status.CurrentLimitHits[1],
      (unsigned long)classic_status.CurrentLimitHits[2],
      (unsigned long)classic_status.CurrentLimitHits[3]);
  /* 保留单轮测试结果，避免 500 ms 动作结束后只看到零给定。 */
  if (count > 0 && (unsigned)count < sizeof(line) && classic_status.SingleTest.Count != 0U)
  {
    int extra = snprintf(line + count, sizeof(line) - (unsigned)count,
        "SINGLE count=%lu id=%u given=%d peakRPM=%lu peakIFb=%lu queued=%lu\r\n",
        (unsigned long)classic_status.SingleTest.Count,
        (unsigned)classic_status.SingleTest.MotorID,
        classic_status.SingleTest.GivenCurrent,
        (unsigned long)classic_status.SingleTest.PeakRPM,
        (unsigned long)classic_status.SingleTest.PeakCurrent,
        (unsigned long)classic_status.SingleTest.QueuedFrames);
    if (extra < 0 || (unsigned)extra >= sizeof(line) - (unsigned)count) return;
    count += extra;
  }
  if (count > 0 && (size_t)count < sizeof(line))
  {
    static const char *const names[] = {"ALL", "CHASSIS", "YAW", "DISC"};
    static const char *const sources[] = {"OFF", "RADIO", "KEYBOARD"};
    int n = snprintf(line + count, sizeof(line) - (size_t)count,
                     "LOWER mode=%s source=%s ready=%u A=%u B=%u C=%u D=%u CH5=%u CH6=%u spin=%u raised=%u friction=%u fready=%u feed=%u event=%u\r\n",
                     names[LowerMode_Get()], sources[LowerControl_Read()->Source],
                     (unsigned)LowerControl_Read()->Ready, input.SA, input.SB, input.SC, input.SD,
                     input.Receiver.Input.ET08.Raw[4], input.Receiver.Input.ET08.Raw[5],
                     (unsigned)LowerControl_Read()->Spin,
                     (unsigned)LowerControl_Read()->Raised,
                     (unsigned)LowerControl_Read()->FrictionRequested,
                     (unsigned)LowerControl_Read()->FrictionReady,
                     LowerControl_Read()->FeedCount, LowerControl_Read()->FeedSequence);
    if (n < 0 || (size_t)n >= sizeof(line) - (size_t)count) return;
    count += n;
    TwoBoard_FrictionTelemetryTypeDef frictionTelemetry;
    if (LowerBoard_ReadFrictionTelemetry(&frictionTelemetry))
    {
      n = snprintf(line + count, sizeof(line) - (size_t)count,
          "FRIC rpm=[%d,%d] cur=[%d,%d] age_ms=%lu\r\n",
          frictionTelemetry.RightRPM, frictionTelemetry.LeftRPM,
          frictionTelemetry.RightCurrent, frictionTelemetry.LeftCurrent,
          (unsigned long)(HAL_GetTick() - frictionTelemetry.LastRxTick));
      if (n < 0 || (size_t)n >= sizeof(line) - (size_t)count) return;
      count += n;
    }
    Disc_StatusTypeDef discStatus;
    Disc_GetStatus(&discStatus);
    n = snprintf(line + count, sizeof(line) - (size_t)count,
        "DISC state=%u pending=%u fault=%u pos=%ld target=%.0f rpm=%d cur=%d cmd=%d seq=%lu\r\n",
        (unsigned)discStatus.State, (unsigned)discStatus.PendingBalls,
        (unsigned)discStatus.Fault, (long)discStatus.PositionCounts,
        (double)discStatus.TargetCounts, discStatus.RotorRPM, discStatus.CurrentRaw,
        discStatus.Command, (unsigned long)discStatus.FeedSequence);
    if (n < 0 || (size_t)n >= sizeof(line) - (size_t)count) return;
    count += n;
#if defined(RM2027_GIMBAL_RC_BRIDGE)
    TwoBoard_FoldTelemetryTypeDef fold;
    LowerBoard_ReadFoldTelemetry(&fold);
    n = snprintf(line + count, sizeof(line) - (size_t)count,
        "FOLD status_ok=%u diag_ok=%u phase=%u flags=0x%02X angle=%.3f target=%.3f "
        "velocity=%.3f fault=0x%02X bus_rx=%u last_id=0x%03X esr8=%02X\r\n",
        fold.StatusValid, fold.DiagnosticValid, fold.Phase, fold.Flags, (double)fold.MeasuredRad,
        (double)fold.TargetRad, (double)fold.VelocityRadps, fold.Fault, fold.BusReceived,
        fold.BusLastID, fold.BusEsr);
    if (n < 0 || (size_t)n >= sizeof(line) - (size_t)count) return;
    count += n;
#endif
#if defined(RM2027_CHASSIS_HEADING)
    n = snprintf(line + count, sizeof(line) - (size_t)count,
        "HEAD branch=%u imuReady=%u cal=%u fallback=%u accId=0x%02X gyroId=0x%02X devErr=0x%lX "
        "rateHz=%lu dt_us=%lu jitter_us=%lu samples=%lu err=%lu gaps=%lu calRestart=%lu "
        "bias=[%.4f,%.4f,%.4f] gyro=[%.4f,%.4f,%.4f] accel=[%.2f,%.2f,%.2f] "
        "yawRate=%.4f targetRate=%.4f cmdRate=%.4f intentRate=%.4f "
        "heading=%.4f targetHeading=%.4f recapture=%lu fault=%lu scale=%.3f sat=%u\r\n",
        (unsigned)classic_status.HeadingBranch, (unsigned)classic_status.ImuReady,
        (unsigned)classic_status.ImuCalibrated, (unsigned)classic_status.ImuFallback,
        (unsigned)classic_status.ImuAccelId, (unsigned)classic_status.ImuGyroId,
        (unsigned long)classic_status.ImuDeviceErrorMask,
        (unsigned long)classic_status.ImuRateHz, (unsigned long)classic_status.ImuIntervalUs,
        (unsigned long)classic_status.ImuJitterUs, (unsigned long)classic_status.ImuSamples,
        (unsigned long)classic_status.ImuSampleErrors, (unsigned long)classic_status.ImuGaps,
        (unsigned long)classic_status.ImuCalibrationRestarts,
        (double)classic_status.ImuGyroBiasRadps[0], (double)classic_status.ImuGyroBiasRadps[1],
        (double)classic_status.ImuGyroBiasRadps[2],
        (double)classic_status.ImuGyroRadps[0], (double)classic_status.ImuGyroRadps[1],
        (double)classic_status.ImuGyroRadps[2],
        (double)classic_status.ImuAccelMps2[0], (double)classic_status.ImuAccelMps2[1],
        (double)classic_status.ImuAccelMps2[2],
        (double)classic_status.YawRateRadps, (double)classic_status.TargetYawRateRadps,
        (double)classic_status.CommandYawRateRadps, (double)classic_status.IntentYawRadps,
        (double)classic_status.ImuHeadingRad, (double)classic_status.TargetHeadingRad,
        (unsigned long)classic_status.HeadingRecaptures,
        (unsigned long)classic_status.HeadingFaults, (double)classic_status.TargetScale,
        (unsigned)classic_status.TargetSaturated);
    if (n < 0 || (size_t)n >= sizeof(line) - (size_t)count) return;
    count += n;
#endif
#if defined(RM2027_DISABLE_YAW)
    n = snprintf(line + count, sizeof(line) - (size_t)count, "YAW disabled=1\r\n");
#else
    n = Gimbal_YawFormat(line + count, sizeof(line) - (size_t)count);
#endif
    if (n < 0 || (size_t)n >= sizeof(line) - (size_t)count) return;
    count += n;
  }
  pos = 0U;
  length = count > 0 && (unsigned)count < sizeof(line) ? (unsigned)count : 0U;
}
#endif
