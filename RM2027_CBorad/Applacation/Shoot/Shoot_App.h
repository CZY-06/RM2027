/**
  * @file    Shoot_App.h
  * @brief   乒乓球运输拨盘应用入口。
  */
#ifndef SHOOT_APP_H
#define SHOOT_APP_H                       /*!< 防止重复包含 Shoot_App.h。 */

#include "stm32f4xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Exported functions --------------------------------------------------------*/
HAL_StatusTypeDef ShootApp_Init(CAN_HandleTypeDef *can);
void ShootApp_Poll(void);

#ifdef __cplusplus
}
#endif

#endif /* SHOOT_APP_H */
