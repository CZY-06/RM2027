/**
  * @file    2006_Driver.h
  * @brief   M2006 电机及其 C610 电调的实例配置接口。
  */

#ifndef M2006_DRIVER_H
#define M2006_DRIVER_H                    /*!< 防止重复包含 2006_Driver.h。 */

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

/* Exported types ------------------------------------------------------------*/
/**
  * @brief  M2006 初始化参数。
  */
typedef struct
{
  CAN_HandleTypeDef *CAN;  /*!< 电调连接的 CAN 外设句柄。 */
  uint8_t MotorID;           /*!< C610 电调 ID，取值为 1 至 8。 */
} M2006_InitTypeDef;

/**
  * @brief  单个 M2006 实例的总线地址。
  */
typedef struct
{
  CAN_HandleTypeDef *CAN;  /*!< 此实例使用的 CAN 外设句柄。 */
  uint8_t MotorID;           /*!< C610 电调 ID。 */
  uint16_t FeedbackID;       /*!< 电调反馈帧的标准标识符。 */
  uint16_t CommandID;        /*!< 四台电调共用的指令帧标准标识符。 */
  uint8_t CommandOffset;     /*!< 本电调电流指令在组帧中的起始字节，取值为 0、2、4 或 6。 */
} M2006_HandleTypeDef;

/* Exported functions --------------------------------------------------------*/
void M2006_StructInit(M2006_InitTypeDef *InitStruct);
HAL_StatusTypeDef M2006_Init(M2006_HandleTypeDef *Motor,
                             const M2006_InitTypeDef *InitStruct);

#ifdef __cplusplus
}
#endif

#endif /* M2006_DRIVER_H */
