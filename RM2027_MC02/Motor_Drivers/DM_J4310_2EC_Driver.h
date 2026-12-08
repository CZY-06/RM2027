/**
  * @file    DM_J4310_2EC_Driver.h
  * @brief   DM-J4310-2EC 速度模式配置接口。
  */
#ifndef DMJ4310_DRIVER_H
#define DMJ4310_DRIVER_H

#include "stm32h7xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
  FDCAN_HandleTypeDef *CAN;  /*!< 电机所在总线。 */
  uint16_t MotorID;          /*!< 驱动器配置的 CAN_ID。 */
  uint16_t MasterID;         /*!< 驱动器配置的反馈标准帧 ID。 */
} DMJ4310_InitTypeDef;

typedef struct
{
  FDCAN_HandleTypeDef *CAN;  /*!< 已绑定的总线。 */
  uint16_t MotorID;          /*!< 驱动器自身 ID。 */
  uint16_t FeedbackID;       /*!< 反馈帧 ID，取自 MasterID。 */
  uint16_t CommandID;        /*!< 速度模式指令 ID，等于 CAN_ID + 0x200。 */
} DMJ4310_HandleTypeDef;

void DMJ4310_StructInit(DMJ4310_InitTypeDef *InitStruct);
HAL_StatusTypeDef DMJ4310_Init(DMJ4310_HandleTypeDef *Motor,
                              const DMJ4310_InitTypeDef *InitStruct);

#ifdef __cplusplus
}
#endif
#endif /* DMJ4310_DRIVER_H */
