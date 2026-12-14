/**
  * @file    Classic_App.h
  * @brief   四轮全向底盘应用入口。
  */
#ifndef CLASSIC_APP_H
#define CLASSIC_APP_H                     /*!< 防止重复包含 Classic_App.h。 */

#include "stm32f4xx_hal.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Exported functions --------------------------------------------------------*/
HAL_StatusTypeDef ClassicApp_Init(CAN_HandleTypeDef *can);
void ClassicApp_Poll(void);
bool ClassicApp_KeyboardOverride(void);
void ClassicApp_Report(void);

#ifdef __cplusplus
}
#endif

#endif /* CLASSIC_APP_H */
