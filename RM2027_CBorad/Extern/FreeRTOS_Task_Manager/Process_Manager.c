/**
  * @file    Process_Manager.c
  * @brief   Board application polling owned by FreeRTOS process tasks.
  */
#include "Process_Manager.h"
#include "FreeRTOS.h"
#include "task.h"
#include "Board_Config.h"

#ifdef CAN_AUTOBOOT
#include "auto_boot.h"
#endif

#if defined(RM2027_IMU_DIAG)
#include "Imu_Diagnostic.h"
#elif defined(RM2027_FOLD_ANGLE_TEST)
#include "Fold_Angle_Test.h"
#if defined(RM2027_UPPER_TRANSPORT)
#include "Upper_Transport.h"
#endif
#endif

#if defined(RM2027_GIMBAL_RELAY)
#include "Gimbal_Relay.h"
#endif

#if RM2027_BOARD_ROLE == RM2027_ROLE_LOWER
#include "Board/LowerBoard.h"
#else
#include "Board/UpperBoard.h"
#if defined(RM2027_FOLD_OBSERVE_TEST)
#include "Gimbal/Gimbal_App.h"
#elif defined(RM2027_SHOOT_TEST)
#include "Shoot_Observe.h"
#endif
#endif

/** @brief Own the default task and dispatch one board application's poll cycle. */
void Process_Manager_DefaultTask(void *argument)
{
  (void)argument;
  vTaskPrioritySet(NULL, tskIDLE_PRIORITY);

  for (;;)
  {
#ifdef CAN_AUTOBOOT
    AutoBoot_Poll();
#endif
#if defined(RM2027_IMU_DIAG)
    ImuDiagnostic_Poll();
#elif defined(RM2027_FOLD_ANGLE_TEST)
    FoldAngle_Poll();
#if defined(RM2027_UPPER_TRANSPORT)
    UpperTransport_Poll();
#endif
#elif defined(RM2027_GIMBAL_RELAY)
#if RM2027_BOARD_ROLE == RM2027_ROLE_UPPER
    GimbalApp_Poll(false);
#endif
    GimbalRelay_Poll();
#elif RM2027_BOARD_ROLE == RM2027_ROLE_LOWER
    LowerBoard_Poll();
#else
#if !defined(RM2027_FOLD_OBSERVE_TEST)
    UpperBoard_Poll();
#endif
#if defined(RM2027_FOLD_OBSERVE_TEST)
    GimbalApp_Poll(false);
#elif defined(RM2027_SHOOT_TEST)
    ShootObserve_Poll();
#endif
#endif
  }
}
