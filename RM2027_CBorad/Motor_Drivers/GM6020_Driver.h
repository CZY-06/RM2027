/**
  * @file    GM6020_Driver.h
  * @brief   GM6020 电机的实例配置接口。
  */

#ifndef GM6020_DRIVER_H
#define GM6020_DRIVER_H                   /*!< 防止重复包含 GM6020_Driver.h。 */

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

/* Exported types ------------------------------------------------------------*/
/**
  * @brief  GM6020 初始化参数。
  */
typedef struct
{
  CAN_HandleTypeDef *CAN;  /*!< 驱动器连接的 CAN 外设句柄。 */
  uint8_t MotorID;           /*!< GM6020 驱动器 ID，取值为 1 至 7。 */
} GM6020_InitTypeDef;

/**
  * @brief  单个 GM6020 实例的总线地址。
  */
typedef struct
{
  CAN_HandleTypeDef *CAN;  /*!< 此实例使用的 CAN 外设句柄。 */
  uint8_t MotorID;           /*!< GM6020 驱动器 ID。 */
  uint16_t FeedbackID;       /*!< 驱动器反馈帧的标准标识符。 */
  uint16_t CommandID;        /*!< 四台驱动器共用的指令帧标准标识符。 */
  uint8_t CommandOffset;     /*!< 本驱动器电压指令在组帧中的起始字节，取值为 0、2、4 或 6。 */
} GM6020_HandleTypeDef;

/* Exported functions --------------------------------------------------------*/
void GM6020_StructInit(GM6020_InitTypeDef *InitStruct);
HAL_StatusTypeDef GM6020_Init(GM6020_HandleTypeDef *Motor,
                             const GM6020_InitTypeDef *InitStruct);

#ifdef __cplusplus
}
#endif

#endif /* GM6020_DRIVER_H */
