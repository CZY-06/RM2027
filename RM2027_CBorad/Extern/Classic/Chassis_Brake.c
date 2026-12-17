/**
  * @file    Chassis_Brake.c
  * @brief   四轮在有效遥控驾驶回中后按实测转速反向制动。
  */
#include "Chassis_Brake.h"
#include <math.h>

#define BRAKE_SPEED_RPM 80                  /*!< 四轮全部进入低速窗口的阈值，转子 rpm。 */
#define BRAKE_CURRENT_LIMIT 6000.0f         /*!< 制动电流限幅，C620 原始单位。 */
#define BRAKE_KP_RAW_PER_RPM 4.0f           /*!< 反馈转速到反向电流的比例，原始单位/rpm。 */
#define BRAKE_HOLD_MS 80U                   /*!< 连续低速达到此时长结束制动，ms。 */
#define BRAKE_TIMEOUT_MS 2000U              /*!< 单次制动最长持续时间，ms。 */

/** @brief allow 仅在遥控驾驶松杆且反馈有效时成立，撤销权限立即清除状态。 */
bool Chassis_BrakeUpdate(Chassis_BrakeTypeDef *brake, bool allow, const int16_t rpm[4], uint32_t now)
{
  if (!allow)
  {
    *brake = (Chassis_BrakeTypeDef){0};
    return false;
  }
  bool still = true;
  for (unsigned i = 0; i < 4U; ++i)
  {
    if (rpm[i] > BRAKE_SPEED_RPM || rpm[i] < -BRAKE_SPEED_RPM) still = false;
  }
  if (!brake->Active)
  {
    if (still) return false;
    *brake = (Chassis_BrakeTypeDef){.Active = true, .StartTick = now};
  }
  if (still && !brake->Still) brake->StillTick = now;
  brake->Still = still;
  if ((still && now - brake->StillTick >= BRAKE_HOLD_MS) ||
      now - brake->StartTick >= BRAKE_TIMEOUT_MS) brake->Active = false;
  return brake->Active;
}

/** @brief 输出与实测转速反向的限幅电流，零速时为零。 */
float Chassis_BrakeCurrent(int16_t rpm)
{
  return fminf(BRAKE_CURRENT_LIMIT, fmaxf(-BRAKE_CURRENT_LIMIT, -BRAKE_KP_RAW_PER_RPM * rpm));
}
