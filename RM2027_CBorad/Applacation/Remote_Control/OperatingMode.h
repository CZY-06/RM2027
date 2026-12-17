/**
  * @file    OperatingMode.h
  * @brief   下板远程控制，统一仲裁 ET08 与 UART1 键盘输入。
  */
#ifndef OPERATING_MODE_H
#define OPERATING_MODE_H                  /*!< 防止重复包含 OperatingMode.h。 */

#include "Remote_Control_test.h"

typedef enum { LOWER_ALL, LOWER_CHASSIS, LOWER_YAW, LOWER_DISC } Lower_ModeTypeDef;
typedef enum { CONTROL_OFF, CONTROL_RADIO, CONTROL_KEYBOARD } Control_SourceTypeDef;

typedef struct
{
  Control_SourceTypeDef Source; /*!< A 拨杆选定的来源，离线或档位未知时为 OFF。 */
  float Forward, Left, Turn;    /*!< 分配给底盘的三轴，范围 -1 至 1。 */
  bool Spin;                   /*!< B 上位的底盘自转请求。 */
  float Yaw, Pitch;             /*!< 遥控右杆或鼠标的云台输入比例。 */
  bool RaiseRequested;         /*!< D 上位升起、下位折叠，中间档沿用最近的端点请求。 */
  bool Raised;                 /*!< 上板在线并反馈云台实际已升起。 */
  bool FrictionRequested;      /*!< 遥控 B 中位且已升起时请求摩擦轮。 */
  bool FrictionReady;          /*!< 上板在线并反馈摩擦轮转速就绪。 */
  uint8_t FeedCount;            /*!< 本次请求 1 或 4 球，0 表示无请求。 */
  uint8_t FeedSequence;         /*!< 每次有效吐球请求递增，保持档位不重发事件。 */
  bool Ready, Stop, WaitKey;   /*!< 来源已接管、急停锁存、键盘等待释放。 */
  uint8_t Key, LastKey;        /*!< 有效驾驶键和最近收到的串口字符。 */
  uint32_t KeyCount, KeyErrors;
} Lower_ControlTypeDef;

void LowerControl_SetUpperState(bool online, bool raised, bool frictionReady);
void LowerMode_Poll(const RemoteControlTest_InputTypeDef *input);
bool LowerMode_Allows(Lower_ModeTypeDef module);
Lower_ModeTypeDef LowerMode_Get(void);
const Lower_ControlTypeDef *LowerControl_Read(void);
void LowerControl_CancelKey(void);
bool LowerControl_TakeWheelTest(void);
#if defined(RM2027_PID_TUNE_DIAG)
uint8_t LowerControl_TakeTuneKey(void);
#endif

#endif
