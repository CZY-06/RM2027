#ifndef RC_DT7_H
#define RC_DT7_H                          /*!< 防止重复包含 DT7.h。 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define DT7_FRAME_BYTES 18U               /*!< DT7 接收机单帧数据长度（字节）。 */

typedef struct
{
  int16_t RightX, RightY, LeftX, LeftY; /*!< 原始摇杆值减 1024。 */
  int16_t Dial;                         /*!< 中心化拨轮。 */
  uint8_t SwitchRight, SwitchLeft;      /*!< 1 上，3 中，2 下。 */
  int16_t MouseX, MouseY, MouseZ;
  uint8_t MouseLeft, MouseRight;
  uint16_t Keys;                        /*!< DBUS 键盘位图。 */
} DT7_StateTypeDef;

bool DT7_Decode(const uint8_t *data, size_t size, DT7_StateTypeDef *state);
#endif
