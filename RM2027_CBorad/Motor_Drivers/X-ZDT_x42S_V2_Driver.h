/**
  * @file    X-ZDT_x42S_V2_Driver.h
  * @brief   ZDT_X42S V2.0 板卡 X 固件驱动，CAN / 固定 0x6B 校验。
  */
#ifndef ZDT_X_X42S_V2_DRIVER_H
#define ZDT_X_X42S_V2_DRIVER_H            /*!< 防止重复包含 X-ZDT_x42S_V2_Driver.h。 */
#include "stm32f4xx_hal.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
  CAN_HandleTypeDef *CAN;  /*!< 电机连接的 CAN 外设。 */
  uint8_t Address;           /*!< 实物地址 1 至 255。 */
} ZDT_X_InitTypeDef;

typedef struct
{
  CAN_HandleTypeDef *CAN;
  uint8_t Address;
} ZDT_X_HandleTypeDef;

typedef struct
{
  uint8_t Code;              /*!< 本次回复的功能码。 */
  uint8_t Status;            /*!< 命令回复原码，读数回复为 0。 */
  float SpeedRPM;            /*!< 本次 0x35 回复的有符号转速。 */
  double PositionDeg;        /*!< 本次 0x36 回复的有符号实时角度。 */
} ZDT_X_ReplyTypeDef;

void ZDT_X_StructInit(ZDT_X_InitTypeDef *init);
HAL_StatusTypeDef ZDT_X_Init(ZDT_X_HandleTypeDef *motor, const ZDT_X_InitTypeDef *init);
HAL_StatusTypeDef ZDT_X_Enable(const ZDT_X_HandleTypeDef *motor, uint8_t enable, uint8_t sync);
HAL_StatusTypeDef ZDT_X_Stop(const ZDT_X_HandleTypeDef *motor, uint8_t sync);
HAL_StatusTypeDef ZDT_X_TriggerSync(CAN_HandleTypeDef *can);
HAL_StatusTypeDef ZDT_X_SetSpeed(const ZDT_X_HandleTypeDef *motor, uint8_t direction, uint16_t accelRPMs, uint16_t speedDeciRPM, uint8_t sync);
HAL_StatusTypeDef ZDT_X_SetPosition(const ZDT_X_HandleTypeDef *motor, uint8_t direction, uint16_t accelRPMs, uint16_t decelRPMs, uint16_t speedDeciRPM, uint32_t angleDeciDeg, uint8_t mode, uint8_t sync);
HAL_StatusTypeDef ZDT_X_ReadSpeed(const ZDT_X_HandleTypeDef *motor);
HAL_StatusTypeDef ZDT_X_ReadPosition(const ZDT_X_HandleTypeDef *motor);
HAL_StatusTypeDef ZDT_X_DecodeReply(const ZDT_X_HandleTypeDef *motor, CAN_HandleTypeDef *can,
                                const CAN_RxHeaderTypeDef *header, const uint8_t *data,
                                ZDT_X_ReplyTypeDef *reply);

#ifdef __cplusplus
}
#endif
#endif
