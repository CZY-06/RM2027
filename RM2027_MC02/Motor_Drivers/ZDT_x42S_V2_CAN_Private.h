/**
  * @file    ZDT_x42S_V2_CAN_Private.h
  * @brief   X 和 Emm5.0 共用的经典 CAN 扩展帧分包规则（手册 §4.2）。
  */
#ifndef ZDT_X42S_V2_CAN_PRIVATE_H
#define ZDT_X42S_V2_CAN_PRIVATE_H

#include "stm32h7xx_hal.h"
#include <string.h>

static inline void ZDT_Put16(uint8_t *p, uint16_t value)
{
  p[0] = (uint8_t)(value >> 8);
  p[1] = (uint8_t)value;
}

static inline void ZDT_Put32(uint8_t *p, uint32_t value)
{
  ZDT_Put16(p, (uint16_t)(value >> 16));
  ZDT_Put16(p + 2, (uint16_t)value);
}

/* Body 包含参数及末尾 0x6B。每个 CAN 包重复功能码，再携带最多 7 字节。 */
static inline HAL_StatusTypeDef ZDT_Send(FDCAN_HandleTypeDef *can, uint8_t address,
                                        uint8_t code, const uint8_t *body, uint8_t length)
{
  FDCAN_TxHeaderTypeDef header = {0};
  header.IdType = FDCAN_EXTENDED_ID;
  header.TxFrameType = FDCAN_DATA_FRAME;
  header.FDFormat = FDCAN_CLASSIC_CAN;
  header.BitRateSwitch = FDCAN_BRS_OFF;
  header.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
  header.TxEventFifoControl = FDCAN_NO_TX_EVENTS;

  /* 同一核心上整条命令连续入队，避免 FIFO 空间不足造成半包。 */
  uint32_t mask = __get_PRIMASK();
  __disable_irq();
  HAL_StatusTypeDef status = HAL_BUSY;
  if (HAL_FDCAN_GetTxFifoFreeLevel(can) >= (length + 6U) / 7U)
  {
    for (uint8_t pos = 0U; pos < length; pos += 7U)
    {
      uint8_t frame[8] = {code};
      uint8_t count = length - pos;
      if (count > 7U)
      {
        count = 7U;
      }
      memcpy(frame + 1, body + pos, count);
      header.Identifier = ((uint32_t)address << 8) | (pos / 7U);
      /* 本工程 STM32H7 HAL 的经典 CAN DLC 枚举值等于字节数。 */
      header.DataLength = count + 1U;
      status = HAL_FDCAN_AddMessageToTxFifoQ(can, &header, frame);
      if (status != HAL_OK)
      {
        break;
      }
    }
  }
  __set_PRIMASK(mask);
  return status;
}
#endif
