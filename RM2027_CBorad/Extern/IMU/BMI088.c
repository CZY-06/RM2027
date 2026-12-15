/**
  * @file    BMI088.c
  * @brief   BMI088 SPI 寄存器读写。加速度计读操作含一个哑字节，陀螺仪不含。
  */
#include "IMU/BMI088.h"
#include <stddef.h>

#define BMI088_SPI_TIMEOUT_MS 2U          /*!< 单帧 SPI 传输超时，ms。 */
#define BMI088_VERIFY_ATTEMPTS 3U         /*!< 寄存器配置写后回读次数。 */

static bool Transfer(BMI088_HandleTypeDef *handle, const uint8_t *tx, uint8_t *rx, uint16_t length)
{
  if (handle == NULL || handle->Spi == NULL || length == 0U)
  {
    return false;
  }
  if (HAL_SPI_TransmitReceive(handle->Spi, (uint8_t *)tx, rx, length,
                              BMI088_SPI_TIMEOUT_MS) != HAL_OK)
  {
    handle->ErrorMask |= 1U;
    return false;
  }
  return true;
}

/** @brief 加速度计片选期间发送地址和可选哑字节，再读回 length 字节。 */
static bool AccelRead(BMI088_HandleTypeDef *handle, uint8_t reg, uint8_t *data, uint16_t length)
{
  if (data == NULL || length == 0U || length > 6U)
  {
    return false;
  }
  uint8_t tx[8] = {0};
  uint8_t rx[8] = {0};
  tx[0] = reg | 0x80U;
  tx[1] = 0U;
  HAL_GPIO_WritePin(handle->AccelCsPort, handle->AccelCsPin, GPIO_PIN_RESET);
  bool ok = Transfer(handle, tx, rx, (uint16_t)(length + 2U));
  HAL_GPIO_WritePin(handle->AccelCsPort, handle->AccelCsPin, GPIO_PIN_SET);
  if (ok)
  {
    for (uint16_t i = 0U; i < length; ++i)
    {
      data[i] = rx[i + 2U];
    }
  }
  return ok;
}

static bool AccelWrite(BMI088_HandleTypeDef *handle, uint8_t reg, uint8_t value)
{
  uint8_t tx[2] = {reg, value};
  uint8_t rx[2] = {0};
  HAL_GPIO_WritePin(handle->AccelCsPort, handle->AccelCsPin, GPIO_PIN_RESET);
  bool ok = Transfer(handle, tx, rx, 2U);
  HAL_GPIO_WritePin(handle->AccelCsPort, handle->AccelCsPin, GPIO_PIN_SET);
  return ok;
}

static bool GyroRead(BMI088_HandleTypeDef *handle, uint8_t reg, uint8_t *data, uint16_t length)
{
  if (data == NULL || length == 0U || length > 8U)
  {
    return false;
  }
  uint8_t tx[9] = {0};
  uint8_t rx[9] = {0};
  tx[0] = reg | 0x80U;
  HAL_GPIO_WritePin(handle->GyroCsPort, handle->GyroCsPin, GPIO_PIN_RESET);
  bool ok = Transfer(handle, tx, rx, (uint16_t)(length + 1U));
  HAL_GPIO_WritePin(handle->GyroCsPort, handle->GyroCsPin, GPIO_PIN_SET);
  if (ok)
  {
    for (uint16_t i = 0U; i < length; ++i)
    {
      data[i] = rx[i + 1U];
    }
  }
  return ok;
}

static bool GyroWrite(BMI088_HandleTypeDef *handle, uint8_t reg, uint8_t value)
{
  uint8_t tx[2] = {reg, value};
  uint8_t rx[2] = {0};
  HAL_GPIO_WritePin(handle->GyroCsPort, handle->GyroCsPin, GPIO_PIN_RESET);
  bool ok = Transfer(handle, tx, rx, 2U);
  HAL_GPIO_WritePin(handle->GyroCsPort, handle->GyroCsPin, GPIO_PIN_SET);
  return ok;
}

static bool AccelWriteVerified(BMI088_HandleTypeDef *handle, uint8_t reg, uint8_t value)
{
  for (uint8_t attempt = 0U; attempt < BMI088_VERIFY_ATTEMPTS; ++attempt)
  {
    if (!AccelWrite(handle, reg, value))
    {
      return false;
    }
    HAL_Delay(1U);
    uint8_t readBack = 0U;
    if (!AccelRead(handle, reg, &readBack, 1U))
    {
      return false;
    }
    if (readBack == value)
    {
      return true;
    }
  }
  return false;
}

static bool GyroWriteVerified(BMI088_HandleTypeDef *handle, uint8_t reg, uint8_t value)
{
  for (uint8_t attempt = 0U; attempt < BMI088_VERIFY_ATTEMPTS; ++attempt)
  {
    if (!GyroWrite(handle, reg, value))
    {
      return false;
    }
    HAL_Delay(1U);
    uint8_t readBack = 0U;
    if (!GyroRead(handle, reg, &readBack, 1U))
    {
      return false;
    }
    if (readBack == value)
    {
      return true;
    }
  }
  return false;
}

static bool InitAccel(BMI088_HandleTypeDef *handle)
{
  uint8_t id = 0U;
  /* 上电后先产生片选上升沿切到 SPI 模式；复位前 ID 可能仍为 0，不能据此提前退出。 */
  if (!AccelRead(handle, 0x00U, &id, 1U))
  {
    return false;
  }
  HAL_Delay(1U);
  if (!AccelRead(handle, 0x00U, &id, 1U))
  {
    return false;
  }
  if (!AccelWrite(handle, 0x7EU, 0xB6U))
  {
    return false;
  }
  HAL_Delay(100U);
  if (!AccelRead(handle, 0x00U, &id, 1U))
  {
    return false;
  }
  HAL_Delay(1U);
  if (!AccelRead(handle, 0x00U, &id, 1U))
  {
    return false;
  }
  handle->AccelId = id;
  if (id != BMI088_ACCEL_CHIP_ID_VALUE)
  {
    return false;
  }

  /* 打开加速度计、800 Hz 正常滤波、±6g，并把数据就绪映射到 INT1。 */
  static const uint8_t registers[][2] = {
    {0x7DU, 0x04U}, {0x7CU, 0x00U}, {0x40U, 0xABU},
    {0x41U, 0x01U}, {0x53U, 0x08U}, {0x58U, 0x04U}
  };
  for (unsigned i = 0U; i < sizeof(registers) / sizeof(registers[0]); ++i)
  {
    if (!AccelWriteVerified(handle, registers[i][0], registers[i][1]))
    {
      return false;
    }
  }
  return true;
}

static bool InitGyro(BMI088_HandleTypeDef *handle)
{
  uint8_t id = 0U;
  if (!GyroRead(handle, 0x00U, &id, 1U))
  {
    return false;
  }
  HAL_Delay(1U);
  if (!GyroRead(handle, 0x00U, &id, 1U))
  {
    return false;
  }
  handle->GyroId = id;
  if (id != BMI088_GYRO_CHIP_ID_VALUE)
  {
    return false;
  }
  if (!GyroWrite(handle, 0x14U, 0xB6U))
  {
    return false;
  }
  HAL_Delay(80U);
  if (!GyroRead(handle, 0x00U, &id, 1U))
  {
    return false;
  }
  handle->GyroId = id;
  if (id != BMI088_GYRO_CHIP_ID_VALUE)
  {
    return false;
  }

  /* ±2000°/s、2000 Hz 输出/230 Hz 带宽、正常模式，数据就绪映射到 INT3。 */
  static const uint8_t registers[][2] = {
    {0x0FU, 0x00U}, {0x10U, 0x81U}, {0x11U, 0x00U},
    {0x15U, 0x80U}, {0x16U, 0x00U}, {0x18U, 0x01U}
  };
  for (unsigned i = 0U; i < sizeof(registers) / sizeof(registers[0]); ++i)
  {
    if (!GyroWriteVerified(handle, registers[i][0], registers[i][1]))
    {
      return false;
    }
  }
  return true;
}

/**
  * @brief  检查两颗芯片的识别值并写入采样配置。
  * @param  handle 接收句柄状态的实例。
  * @param  spi 已初始化的 SPI1。
  * @param  accelCsPort/accelCsPin 加速度计片选，C 板为 PA4。
  * @param  gyroCsPort/gyroCsPin 陀螺仪片选，C 板为 PB0。
  * @retval true 初始化完成。
  */
bool BMI088_Init(BMI088_HandleTypeDef *handle, SPI_HandleTypeDef *spi,
                 GPIO_TypeDef *accelCsPort, uint16_t accelCsPin,
                 GPIO_TypeDef *gyroCsPort, uint16_t gyroCsPin)
{
  if (handle == NULL || spi == NULL || accelCsPort == NULL || gyroCsPort == NULL)
  {
    return false;
  }
  *handle = (BMI088_HandleTypeDef){
    .Spi = spi,
    .AccelCsPort = accelCsPort,
    .GyroCsPort = gyroCsPort,
    .AccelCsPin = accelCsPin,
    .GyroCsPin = gyroCsPin
  };
  HAL_GPIO_WritePin(accelCsPort, accelCsPin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(gyroCsPort, gyroCsPin, GPIO_PIN_SET);

  bool accelOk = InitAccel(handle);
  if (!accelOk)
  {
    handle->ErrorMask |= (handle->AccelId != BMI088_ACCEL_CHIP_ID_VALUE) ? 2U : 8U;
  }
  bool gyroOk = InitGyro(handle);
  if (!gyroOk)
  {
    handle->ErrorMask |= (handle->GyroId != BMI088_GYRO_CHIP_ID_VALUE) ? 4U : 16U;
  }
  handle->Ready = accelOk && gyroOk;
  return handle->Ready;
}

/**
  * @brief  一次片选连续读回陀螺仪芯片 ID 和 X/Y/Z 原始值。
  * @param  handle 已初始化句柄。
  * @param  data 8 字节，data[0] 为芯片 ID，data[2..7] 为三轴小端原始值。
  * @retval true 传输成功。
  */
bool BMI088_ReadGyroBlock(BMI088_HandleTypeDef *handle, uint8_t data[8])
{
  if (handle == NULL || data == NULL || !handle->Ready)
  {
    return false;
  }
  if (!GyroRead(handle, 0x00U, data, 8U))
  {
    handle->ErrorMask |= 1U;
    return false;
  }
  return true;
}

bool BMI088_ReadGyro(BMI088_HandleTypeDef *handle, int16_t xyz[3])
{
  if (handle == NULL || xyz == NULL)
  {
    return false;
  }
  uint8_t data[8] = {0};
  if (!BMI088_ReadGyroBlock(handle, data) || data[0] != BMI088_GYRO_CHIP_ID_VALUE)
  {
    return false;
  }
  for (unsigned i = 0U; i < 3U; ++i)
  {
    xyz[i] = (int16_t)(((uint16_t)data[2U + i * 2U + 1U] << 8) | data[2U + i * 2U]);
  }
  return true;
}

bool BMI088_ReadAccel(BMI088_HandleTypeDef *handle, int16_t xyz[3])
{
  if (handle == NULL || xyz == NULL || !handle->Ready)
  {
    return false;
  }
  uint8_t data[6] = {0};
  if (!AccelRead(handle, 0x12U, data, 6U))
  {
    handle->ErrorMask |= 1U;
    return false;
  }
  for (unsigned i = 0U; i < 3U; ++i)
  {
    xyz[i] = (int16_t)(((uint16_t)data[i * 2U + 1U] << 8) | data[i * 2U]);
  }
  return true;
}
