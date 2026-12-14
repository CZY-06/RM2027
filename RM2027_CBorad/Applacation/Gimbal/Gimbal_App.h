/**
  * @file    Gimbal_App.h
  * @brief   Yaw 与折叠轴应用入口。
  */
#ifndef GIMBAL_APP_H
#define GIMBAL_APP_H                      /*!< 防止重复包含 Gimbal_App.h。 */

#include "stm32f4xx_hal.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Exported functions --------------------------------------------------------*/
HAL_StatusTypeDef GimbalApp_Init(CAN_HandleTypeDef *can, UART_HandleTypeDef *uart);
void GimbalApp_Poll(bool keyboardOverride);

#ifdef __cplusplus
}
#endif

#endif /* GIMBAL_APP_H */
