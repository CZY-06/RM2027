/**
  * @file    Gimbal_App.c
  * @brief   Yaw 与折叠轴应用入口，转交执行层处理。
  */
#include "Gimbal_App.h"
#include "Board_Config.h"
#if RM2027_BOARD_ROLE == RM2027_ROLE_LOWER
#include "Gimbal/Yaw_Axis.h"
#else
#include "Fold_Observe.h"
#endif

/**
  * @brief  按板卡角色初始化 Yaw 或折叠轴观察。
  * @param  can 本板 CAN2。下板由 LowerBoard_Init 统一启动 CAN2，上板由折叠观察入口启动。
  * @param  uart 上层板观察输出使用的 UART1。
  * @retval 当前角色执行层的 HAL 初始化结果。
  */
HAL_StatusTypeDef GimbalApp_Init(CAN_HandleTypeDef *can, UART_HandleTypeDef *uart)
{
#if RM2027_BOARD_ROLE == RM2027_ROLE_LOWER
  (void)uart;
  return Gimbal_YawTestInit(can);
#else
  return Gimbal_TestInit(can, uart);
#endif
}

/**
  * @brief  按板卡角色轮询 Yaw 或折叠轴观察。
  * @param  keyboardOverride 底盘键盘或急停接管标志，上层板忽略此值。
  * @retval None
  */
void GimbalApp_Poll(bool keyboardOverride)
{
#if RM2027_BOARD_ROLE == RM2027_ROLE_LOWER
  Gimbal_YawTestPoll(keyboardOverride);
#else
  (void)keyboardOverride;
  Gimbal_TestPoll();
#endif
}
