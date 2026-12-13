/**
  * @file    Shoot_App.c
  * @brief   乒乓球运输拨盘应用入口，转交执行层处理。
  */
#include "Shoot_App.h"
#include "Shoot/Transport_Disc.h"

#include "Board_Config.h"

#if RM2027_BOARD_ROLE == RM2027_ROLE_LOWER

/**
  * @brief  初始化独立台架的运输拨盘和接收过滤器。
  * @param  can 已初始化的底盘 CAN2。
  * @retval 运输拨盘执行层的 HAL 初始化结果。
  */
HAL_StatusTypeDef ShootApp_Init(CAN_HandleTypeDef *can)
{
  return Disc_TestInit(can);
}

/**
  * @brief  轮询拨盘输入、反馈和速度控制。
  * @retval None
  */
void ShootApp_Poll(void)
{
  /* 单球角度尚待实测，输入层已保存 1/4 球请求，当前维持零电流。 */
  Disc_Stop();
}
#endif
