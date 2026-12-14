/**
  * @file    Remote_Control_test.h
  * @brief   各单项测试共用的遥控器输入与拨杆映射。
  */
#ifndef REMOTE_CONTROL_TEST_H
#define REMOTE_CONTROL_TEST_H             /*!< 防止重复包含 Remote_Control_test.h。 */

#include "RC_Control.h"

typedef struct
{
  RC_StateTypeDef Receiver;  /*!< 同一次接收快照，含原始通道与诊断计数。 */
  float Forward;             /*!< 左杆前后，无量纲，范围 -1 至 1。 */
  float Left;                /*!< 左杆左右，已按协议修正方向。 */
  float Turn;                /*!< 右杆横向，已按协议修正方向。 */
  float Pitch;               /*!< 右杆纵向比例，方向沿用接收机原始值。 */
  uint8_t SA;                /*!< 输入来源拨杆，当前六态配置可识别上、下。 */
  uint8_t SD;                /*!< 折叠升起拨杆，当前六态配置可识别上、下。 */
  uint8_t SB;                /*!< ET08 SB 上、中、下为 0、1、2，未知为 0xFF。 */
  uint8_t SC;                /*!< ET08 SC 上、中、下为 0、1、2，未知为 0xFF。 */
} RemoteControlTest_InputTypeDef;

HAL_StatusTypeDef RemoteControlTest_Init(UART_HandleTypeDef *uart, RC_Protocol protocol);
void RemoteControlTest_Poll(void);
bool RemoteControlTest_Read(RemoteControlTest_InputTypeDef *input);

#endif /* REMOTE_CONTROL_TEST_H */
