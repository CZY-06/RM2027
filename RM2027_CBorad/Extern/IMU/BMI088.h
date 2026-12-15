/**
  * @file    BMI088.h
  * @brief   下板 C 板 BMI088 加速度计/陀螺仪的 SPI 寄存器访问。
  */
#ifndef RM2027_BMI088_H
#define RM2027_BMI088_H                   /*!< 防止重复包含 BMI088.h。 */

#include "stm32f4xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

#define BMI088_ACCEL_CHIP_ID_VALUE 0x1EU /*!< 加速度计芯片识别值。 */
#define BMI088_GYRO_CHIP_ID_VALUE  0x0FU /*!< 陀螺仪芯片识别值。 */
#define BMI088_GYRO_RADPS_PER_LSB  0.00106526443f /*!< ±2000°/s 量程下每 LSB 对应的角速度，rad/s。 */
#define BMI088_ACCEL_MPS2_PER_LSB  0.00179443359375f /*!< ±6g 量程下每 LSB 对应的加速度，m/s²。 */

typedef struct
{
  SPI_HandleTypeDef *Spi;        /*!< 已初始化的 SPI1，模式 3。 */
  GPIO_TypeDef *AccelCsPort;     /*!< 加速度计片选端口。 */
  GPIO_TypeDef *GyroCsPort;      /*!< 陀螺仪片选端口。 */
  uint16_t AccelCsPin;           /*!< 加速度计片选引脚。 */
  uint16_t GyroCsPin;            /*!< 陀螺仪片选引脚。 */
  uint8_t AccelId;               /*!< 读回的加速度计芯片识别值。 */
  uint8_t GyroId;                /*!< 读回的陀螺仪芯片识别值。 */
  uint32_t ErrorMask;            /*!< 诊断错误位：1 SPI，2 加速度计识别，4 陀螺仪识别，8 加速度计配置，16 陀螺仪配置。 */
  bool Ready;                    /*!< 芯片识别及配置均已通过。 */
} BMI088_HandleTypeDef;

bool BMI088_Init(BMI088_HandleTypeDef *handle, SPI_HandleTypeDef *spi,
                 GPIO_TypeDef *accelCsPort, uint16_t accelCsPin,
                 GPIO_TypeDef *gyroCsPort, uint16_t gyroCsPin);
bool BMI088_ReadGyroBlock(BMI088_HandleTypeDef *handle, uint8_t data[8]);
bool BMI088_ReadGyro(BMI088_HandleTypeDef *handle, int16_t xyz[3]);
bool BMI088_ReadAccel(BMI088_HandleTypeDef *handle, int16_t xyz[3]);
#endif
