/**
  * @file    Yaw_Diagnostics.c
  * @brief   独立 Yaw 测试的 UART1 状态报告。
  */
#include "Gimbal/Yaw_Axis.h"
#include "Board_Config.h"
#include "can.h"
#include <stdio.h>

#if RM2027_BOARD_ROLE == RM2027_ROLE_LOWER
/** @brief 向调用者的 UART1 文本缓冲区写入 Yaw 状态行。 */
int Gimbal_YawFormat(char *line, size_t size)
{
  return snprintf(line, size,
        "YAW fw=MIT_DIAG_1 role=1 txID=0x006 rc=%u selected=%u SB=%u online=%u armed=%u state=%u phase=%u "
        "why=0x%03lX ch5=%u sw=%u rx=%d rate_mrad_s=%d mode=%lu modeRead=%u pmaxRead=%u params=%u pmax=%.3f vmax=%.3f tmax=%.3f "
        "pos_rad=%.3f target_rad=%.3f posRaw=%u velRaw=%u frames=%lu age=%lu "
        "lastCmd=0x%02X enableReq=%lu enableTimeout=%lu pending=%u txOK=%lu txFail=%lu ESR=0x%08lX\r\n",
        (unsigned)gimbal_yaw_status.RemoteOnline,
        (unsigned)gimbal_yaw_status.Selected, (unsigned)gimbal_yaw_status.SBPosition,
        (unsigned)gimbal_yaw_status.Online, (unsigned)gimbal_yaw_status.Armed,
        (unsigned)gimbal_yaw_status.State, (unsigned)gimbal_yaw_status.Phase,
        (unsigned long)gimbal_yaw_status.BlockMask, (unsigned)gimbal_yaw_status.SwitchRaw,
        (unsigned)gimbal_yaw_status.SwitchCombined,
        gimbal_yaw_status.RightX, (int)(gimbal_yaw_status.TargetRadps * 1000.0f),
        (unsigned long)gimbal_yaw_status.MotorMode, (unsigned)gimbal_yaw_status.ModeReceived,
        (unsigned)gimbal_yaw_status.PositionMaxReceived, (unsigned)gimbal_yaw_status.ParametersReady,
        (double)gimbal_yaw_status.PositionMax, (double)gimbal_yaw_status.VelocityMax,
        (double)gimbal_yaw_status.TorqueMax, (double)gimbal_yaw_status.PositionRad,
        (double)gimbal_yaw_status.TargetRad,
        (unsigned)gimbal_yaw_status.PositionRaw, (unsigned)gimbal_yaw_status.VelocityRaw,
        (unsigned long)gimbal_yaw_status.Frames,
        (unsigned long)(HAL_GetTick() - gimbal_yaw_status.LastTick),
        (unsigned)gimbal_yaw_status.LastCommand, (unsigned long)gimbal_yaw_status.EnableRequests,
        (unsigned long)gimbal_yaw_status.EnableTimeouts,
        (unsigned)gimbal_yaw_status.TxPending,
        (unsigned long)gimbal_yaw_status.TxOK, (unsigned long)gimbal_yaw_status.TxFailed,
        (unsigned long)hcan2.Instance->ESR);
}
#endif
