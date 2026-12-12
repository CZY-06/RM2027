/**
  * @file    OperatingMode.h
  * @brief   下板远程控制，统一仲裁 ET08 与 UART1 键盘输入。
  */
#ifndef OPERATING_MODE_H
#define OPERATING_MODE_H

#include "Remote_Control_test.h"

typedef enum { LOWER_ALL, LOWER_CHASSIS, LOWER_YAW, LOWER_DISC } Lower_ModeTypeDef;
typedef enum { CONTROL_OFF, CONTROL_RADIO, CONTROL_KEYBOARD } Control_SourceTypeDef;

typedef struct
{
  Control_SourceTypeDef Source; /*!< A 拨杆选定的来源，离线或档位未知时为 OFF。 */
  float Forward, Left, Turn;    /*!< 分配给底盘的三轴，范围 -1 至 1。 */
  bool Spin;                   /*!< C 上位的底盘自转请求。 */
  bool Ready, Stop, WaitKey;   /*!< 来源已接管、急停锁存、键盘等待释放。 */
  uint8_t Key, LastKey;        /*!< 有效驾驶键和最近收到的串口字符。 */
  uint32_t KeyCount, KeyErrors;
} Lower_ControlTypeDef;

void LowerMode_Poll(const RemoteControlTest_InputTypeDef *input);
bool LowerMode_Allows(Lower_ModeTypeDef module);
Lower_ModeTypeDef LowerMode_Get(void);
const Lower_ControlTypeDef *LowerControl_Read(void);
void LowerControl_CancelKey(void);
bool LowerControl_TakeWheelTest(void);

#endif
