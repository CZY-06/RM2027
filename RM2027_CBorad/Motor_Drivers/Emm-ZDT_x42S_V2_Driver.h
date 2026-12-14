/**
  * @file    Emm-ZDT_x42S_V2_Driver.h
  * @brief   ZDT_X42S V2.0 板卡 Emm5.0 固件驱动，CAN / 固定 0x6B 校验。
  */
#ifndef ZDT_EMM_X42S_V2_DRIVER_H
#define ZDT_EMM_X42S_V2_DRIVER_H          /*!< 防止重复包含 Emm-ZDT_x42S_V2_Driver.h。 */
#include "stm32f4xx_hal.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
  CAN_HandleTypeDef *CAN;  /*!< 电机连接的 CAN 外设。 */
  uint8_t Address;           /*!< 实物地址 1 至 255。 */
} ZDT_Emm_InitTypeDef;

typedef struct
{
  CAN_HandleTypeDef *CAN;
  uint8_t Address;
} ZDT_Emm_HandleTypeDef;

typedef struct
{
  uint8_t Code;              /*!< 本次回复的功能码。 */
  uint8_t Status;            /*!< 命令回复原码，读数回复为 0。 */
  float SpeedRPM;            /*!< 本次 0x35 回复的有符号转速。 */
  double PositionDeg;        /*!< 本次 0x36 回复的有符号实时角度。 */
} ZDT_Emm_ReplyTypeDef;

void ZDT_Emm_StructInit(ZDT_Emm_InitTypeDef *init);
HAL_StatusTypeDef ZDT_Emm_Init(ZDT_Emm_HandleTypeDef *motor, const ZDT_Emm_InitTypeDef *init);
HAL_StatusTypeDef ZDT_Emm_Enable(const ZDT_Emm_HandleTypeDef *motor, uint8_t enable, uint8_t sync);
HAL_StatusTypeDef ZDT_Emm_Stop(const ZDT_Emm_HandleTypeDef *motor, uint8_t sync);
HAL_StatusTypeDef ZDT_Emm_TriggerSync(CAN_HandleTypeDef *can);
HAL_StatusTypeDef ZDT_Emm_SetSpeed(const ZDT_Emm_HandleTypeDef *motor, uint8_t direction, uint16_t speedRPM, uint8_t accelLevel, uint8_t sync);
HAL_StatusTypeDef ZDT_Emm_SetPosition(const ZDT_Emm_HandleTypeDef *motor, uint8_t direction, uint16_t speedRPM, uint8_t accelLevel, uint32_t pulses, uint8_t mode, uint8_t sync);
HAL_StatusTypeDef ZDT_Emm_ReadSpeed(const ZDT_Emm_HandleTypeDef *motor);
HAL_StatusTypeDef ZDT_Emm_ReadPosition(const ZDT_Emm_HandleTypeDef *motor);
HAL_StatusTypeDef ZDT_Emm_DecodeReply(const ZDT_Emm_HandleTypeDef *motor, CAN_HandleTypeDef *can,
                                const CAN_RxHeaderTypeDef *header, const uint8_t *data,
                                ZDT_Emm_ReplyTypeDef *reply);

#ifdef __cplusplus
}
#endif
#endif
