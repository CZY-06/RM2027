/**
  * @file    DM_ControlMode.h
  * @brief   DM-J4310-2EC 与 DM-J4340-2EC 的本地协议配置。
  */
#ifndef DM_CONTROL_MODE_H
#define DM_CONTROL_MODE_H

#include <stdint.h>

typedef enum
{
  DM_MODE_DEFAULT = 0,           /*!< 未指定时沿用速度模式。 */
  DM_MODE_MIT = 1,               /*!< MIT 模式。 */
  DM_MODE_POSITION_VELOCITY = 2, /*!< 位置速度模式。 */
  DM_MODE_VELOCITY = 3,          /*!< 速度模式。 */
  DM_MODE_FORCE_POSITION = 4     /*!< 力位混控模式。 */
} DM_ControlModeTypeDef;

/** @brief 按模式计算标准帧地址，返回 0xFFFF 表示配置无效。 */
static inline uint16_t DM_CommandID(DM_ControlModeTypeDef mode, uint16_t motorID)
{
  uint16_t offset;
  switch (mode)
  {
    case DM_MODE_MIT:               offset = 0x000U; break;
    case DM_MODE_POSITION_VELOCITY: offset = 0x100U; break;
    case DM_MODE_DEFAULT:
    case DM_MODE_VELOCITY:          offset = 0x200U; break;
    case DM_MODE_FORCE_POSITION:    offset = 0x300U; break;
    default: return 0xFFFFU;
  }
  return motorID <= 0x7FFU - offset ? (uint16_t)(motorID + offset) : 0xFFFFU;
}

#endif /* DM_CONTROL_MODE_H */
