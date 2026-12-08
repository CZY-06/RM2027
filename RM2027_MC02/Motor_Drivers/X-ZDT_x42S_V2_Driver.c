/**
  * @file    X-ZDT_x42S_V2_Driver.c
  * @brief   X 固件动作命令与应答解析。
  */
#include "X-ZDT_x42S_V2_Driver.h"
#include "ZDT_x42S_V2_CAN_Private.h"

/**
  * @brief  填写默认地址和总线。
  * @param  init 配置结构体。
  * @retval None
  */
void ZDT_X_StructInit(ZDT_X_InitTypeDef *init)
{
  if (init != NULL)
  {
    init->CAN = NULL;
    init->Address = 1U;
  }
}

/**
  * @brief  绑定一个电机实例。
  * @param  motor 目标实例。
  * @param  init 与实物一致的配置。
  * @retval HAL_OK 成功，HAL_ERROR 配置无效。
  */
HAL_StatusTypeDef ZDT_X_Init(ZDT_X_HandleTypeDef *motor, const ZDT_X_InitTypeDef *init)
{
  if ((motor == NULL) || (init == NULL) || (init->CAN == NULL) || (init->Address == 0U))
  {
    return HAL_ERROR;
  }
  motor->CAN = init->CAN;
  motor->Address = init->Address;
  return HAL_OK;
}

/**
  * @brief  设置电机使能状态。
  * @param  motor 已初始化的实例。
  * @param  enable 1 锁轴，0 失能。
  * @param  sync 0 立即执行，1 缓存等待同步。
  * @retval HAL_OK 已入队，HAL_BUSY 空间不足，HAL_ERROR 参数无效或 HAL 报错。
  */
HAL_StatusTypeDef ZDT_X_Enable(const ZDT_X_HandleTypeDef *motor, uint8_t enable, uint8_t sync)
{
  if ((motor == NULL) ||
      (motor->CAN == NULL) ||
      (motor->Address == 0U) ||
      (enable > 1U) ||
      (sync > 1U))
  {
    return HAL_ERROR;
  }
  uint8_t body[] = {0xAB, enable, sync, 0x6B};
  return ZDT_Send(motor->CAN, motor->Address, 0xF3, body, sizeof(body));
}

/**
  * @brief  停止当前运动。
  * @param  motor 已初始化的实例。
  * @param  sync 0 立即执行，1 缓存等待同步。
  * @retval HAL_OK 已入队，HAL_BUSY 空间不足，HAL_ERROR 参数无效或 HAL 报错。
  */
HAL_StatusTypeDef ZDT_X_Stop(const ZDT_X_HandleTypeDef *motor, uint8_t sync)
{
  if ((motor == NULL) ||
      (motor->CAN == NULL) ||
      (motor->Address == 0U) ||
      (sync > 1U))
  {
    return HAL_ERROR;
  }
  uint8_t body[] = {0x98, sync, 0x6B};
  return ZDT_Send(motor->CAN, motor->Address, 0xFE, body, sizeof(body));
}

/**
  * @brief  向地址 0 广播同步触发。
  * @param  can 所有待同步电机所在的总线。
  * @retval HAL_OK 已入队，HAL_BUSY 空间不足，HAL_ERROR 参数无效或 HAL 报错。
  */
HAL_StatusTypeDef ZDT_X_TriggerSync(FDCAN_HandleTypeDef *can)
{
  if (can == NULL)
  {
    return HAL_ERROR;
  }
  const uint8_t body[] = {0x66, 0x6B};
  return ZDT_Send(can, 0U, 0xFF, body, sizeof(body));
}

/**
  * @brief  发送速度模式命令。
  * @param  motor 已初始化的实例。
  * @param  direction 0 顺时针，1 逆时针。
  * @param  accelRPMs 加速度 RPM/s。
  * @param  speedDeciRPM 速度，单位 0.1 RPM。
  * @param  sync 0 立即执行，1 缓存等待同步。
  * @retval HAL_OK 已入队，HAL_BUSY 空间不足，HAL_ERROR 参数无效或 HAL 报错。
  */
HAL_StatusTypeDef ZDT_X_SetSpeed(const ZDT_X_HandleTypeDef *motor, uint8_t direction, uint16_t accelRPMs, uint16_t speedDeciRPM, uint8_t sync)
{
  if ((motor == NULL) ||
      (motor->CAN == NULL) ||
      (motor->Address == 0U) ||
      (direction > 1U) ||
      (sync > 1U) ||
      (speedDeciRPM > 30000U))
  {
    return HAL_ERROR;
  }
  uint8_t body[] = {direction, 0, 0, 0, 0, sync, 0x6B};
  ZDT_Put16(body + 1, accelRPMs);
  ZDT_Put16(body + 3, speedDeciRPM);
  return ZDT_Send(motor->CAN, motor->Address, 0xF6, body, sizeof(body));
}

/**
  * @brief  发送位置模式命令。
  * @param  motor 已初始化的实例。
  * @param  direction 0 顺时针，1 逆时针。
  * @param  accelRPMs 加速度 RPM/s。
  * @param  speedDeciRPM 速度，单位 0.1 RPM。
  * @param  decelRPMs 减速度 RPM/s。
  * @param  angleDeciDeg 位置幅值，单位 0.1 度。
  * @param  mode 0 相对上一目标，1 绝对，2 相对实时位置。
  * @param  sync 0 立即执行，1 缓存等待同步。
  * @retval HAL_OK 已入队，HAL_BUSY 空间不足，HAL_ERROR 参数无效或 HAL 报错。
  */
HAL_StatusTypeDef ZDT_X_SetPosition(const ZDT_X_HandleTypeDef *motor, uint8_t direction, uint16_t accelRPMs, uint16_t decelRPMs, uint16_t speedDeciRPM, uint32_t angleDeciDeg, uint8_t mode, uint8_t sync)
{
  if ((motor == NULL) ||
      (motor->CAN == NULL) ||
      (motor->Address == 0U) ||
      (direction > 1U) ||
      (sync > 1U) ||
      (speedDeciRPM > 30000U) ||
      (mode > 2U))
  {
    return HAL_ERROR;
  }
  uint8_t body[] = {direction, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, mode, sync, 0x6B};
  ZDT_Put16(body + 1, accelRPMs);
  ZDT_Put16(body + 3, decelRPMs);
  ZDT_Put16(body + 5, speedDeciRPM);
  ZDT_Put32(body + 7, angleDeciDeg);
  return ZDT_Send(motor->CAN, motor->Address, 0xFD, body, sizeof(body));
}

/**
  * @brief  请求实时转速。
  * @param  motor 已初始化的实例。
  * @retval HAL_OK 已入队，HAL_BUSY 空间不足，HAL_ERROR 参数无效或 HAL 报错。
  */
HAL_StatusTypeDef ZDT_X_ReadSpeed(const ZDT_X_HandleTypeDef *motor)
{
  if ((motor == NULL) ||
      (motor->CAN == NULL) ||
      (motor->Address == 0U))
  {
    return HAL_ERROR;
  }
  const uint8_t body[] = {0x6B};
  return ZDT_Send(motor->CAN, motor->Address, 0x35, body, sizeof(body));
}

/**
  * @brief  请求实时位置。
  * @param  motor 已初始化的实例。
  * @retval HAL_OK 已入队，HAL_BUSY 空间不足，HAL_ERROR 参数无效或 HAL 报错。
  */
HAL_StatusTypeDef ZDT_X_ReadPosition(const ZDT_X_HandleTypeDef *motor)
{
  if ((motor == NULL) ||
      (motor->CAN == NULL) ||
      (motor->Address == 0U))
  {
    return HAL_ERROR;
  }
  const uint8_t body[] = {0x6B};
  return ZDT_Send(motor->CAN, motor->Address, 0x36, body, sizeof(body));
}

/**
  * @brief  解析本实例的单包命令应答或实时读数。
  * @param  motor 实例。
  * @param  can 接收外设。
  * @param  header 接收帧头。
  * @param  data 至少包含 DLC 指定的字节。
  * @param  reply 成功时写入本帧结果。
  * @retval HAL_OK 已解析，HAL_ERROR 帧不匹配或格式错误。
  */
HAL_StatusTypeDef ZDT_X_DecodeReply(const ZDT_X_HandleTypeDef *motor, FDCAN_HandleTypeDef *can,
                                const FDCAN_RxHeaderTypeDef *header, const uint8_t *data,
                                ZDT_X_ReplyTypeDef *reply)
{
  if ((motor == NULL) || (can == NULL) || (can != motor->CAN) ||
      (header == NULL) || (data == NULL) || (reply == NULL) ||
      (header->IdType != FDCAN_EXTENDED_ID) || (header->RxFrameType != FDCAN_DATA_FRAME) ||
      (header->FDFormat != FDCAN_CLASSIC_CAN) ||
      (header->Identifier != ((uint32_t)motor->Address << 8)))
  {
    return HAL_ERROR;
  }
  uint32_t len = header->DataLength;
  if ((len < 3U) || (len > 8U) || (data[len - 1U] != 0x6BU))
  {
    return HAL_ERROR;
  }
  ZDT_X_ReplyTypeDef parsed = {0};
  parsed.Code = data[0];
  if (len == 3U)
  {
    parsed.Status = data[1];
  }
  else if ((data[0] == 0x35U) && (len == 5U) && (data[1] <= 1U))
  {
    uint16_t raw = ((uint16_t)data[2] << 8) | data[3];
    parsed.SpeedRPM = raw * (data[1] ? -1.0f : 1.0f) / 10.0f;
  }
  else if ((data[0] == 0x36U) && (len == 7U) && (data[1] <= 1U))
  {
    uint32_t raw = ((uint32_t)data[2] << 24) | ((uint32_t)data[3] << 16) |
                   ((uint32_t)data[4] << 8) | data[5];
    parsed.PositionDeg = raw * (data[1] ? -1.0 : 1.0) * 0.1;
  }
  else
  {
    return HAL_ERROR;
  }
  *reply = parsed;
  return HAL_OK;
}
