/**
  * @file    gimbal_test.h
  * @brief   上层板折叠角度观察与底盘板 Yaw 遥控测试。
  */
#ifndef GIMBAL_TEST_H
#define GIMBAL_TEST_H

#include "stm32f4xx_hal.h"
#include "RC_Control.h"

typedef struct
{
  uint8_t Online;          /*!< 最近 100 ms 内收到有效反馈。 */
  uint8_t State;           /*!< DM4310 状态码，0 表示失能，1 表示使能。 */
  uint16_t PositionRaw;    /*!< 输出轴绝对位置原始值。 */
  float PositionRad;       /*!< 按单圈绝对位置映射得到的角度，范围约为 [-pi, pi]。 */
  float TravelFromStart;   /*!< 从本次上电首次读数开始的展开角度变化。 */
  float MinTravel;         /*!< 本次手动检查记录到的最小相对角度。 */
  float MaxTravel;         /*!< 本次手动检查记录到的最大相对角度。 */
  uint32_t LastTick;       /*!< 最近反馈到达时间。 */
  uint32_t Frames;         /*!< 有效反馈帧计数。 */
} Gimbal_FoldFeedbackTypeDef;

extern volatile Gimbal_FoldFeedbackTypeDef gimbal_fold_feedback;

HAL_StatusTypeDef Gimbal_TestInit(CAN_HandleTypeDef *can, UART_HandleTypeDef *uart);
void Gimbal_TestPoll(void);

typedef enum
{
  YAW_TEST_DISABLED,
  YAW_TEST_ALIGN_POSITION,
  YAW_TEST_ENABLE,
  YAW_TEST_WAIT_ENABLE,
  YAW_TEST_RUNNING
} Gimbal_YawPhase;

typedef struct
{
  uint8_t Selected;          /*!< SB 上档时为 1，右摇杆横向交给 Yaw。 */
  uint8_t Online;            /*!< Yaw 反馈在 100 ms 内有效。 */
  uint8_t RemoteOnline;      /*!< 遥控器输入有效。 */
  uint8_t Armed;             /*!< 选中 Yaw 后右杆已经回中。 */
  uint8_t State;             /*!< 达妙状态码，0 失能，1 使能。 */
  uint8_t SBPosition;        /*!< 0 上，1 中，2 下，0xFF 无效。 */
  Gimbal_YawPhase Phase;     /*!< 使能与运行阶段。 */
  int16_t RightX;            /*!< 遥控器右杆横向中心化原始值。 */
  float TargetRadps;         /*!< 最近位置指令采用的目标角度变化率，rad/s。 */
  float TargetRad;           /*!< 最近入队的输出轴目标位置，rad。 */
  float PositionRad;         /*!< 按驱动器实际 PMAX 解码的位置，rad。 */
  float PositionMax;         /*!< 通过 CAN 读取的 PMAX。 */
  uint32_t MotorMode;        /*!< 驱动器 CTRL_MODE，2 表示位置速度模式。 */
  uint8_t ModeReceived;      /*!< 已读取 CTRL_MODE。 */
  uint8_t PositionMaxReceived; /*!< 已读取有效 PMAX。 */
  uint8_t ParametersReady;   /*!< 模式为位置速度且位置换算范围有效。 */
  uint16_t PositionRaw;      /*!< 位置原始反馈，换算需按驱动器 PMAX。 */
  uint16_t VelocityRaw;      /*!< 速度原始反馈，换算需按驱动器 VMAX。 */
  uint32_t Frames, LastTick; /*!< 反馈计数与最近到达时间。 */
  uint32_t TxOK, TxFailed;   /*!< CAN 发送完成与发送错误次数。 */
  uint16_t SwitchRaw;        /*!< ET08 CH5 原始值，用于核对物理拨杆映射。 */
  uint8_t SwitchCombined;    /*!< SA/SB 六档索引，0 至 5。 */
  uint8_t TxPending;         /*!< Yaw 帧当前是否在硬件邮箱等待完成。 */
  uint8_t LastCommand;       /*!< 0 位置给定，0x33 参数读取，0xFC 使能，0xFD 失能。 */
  uint32_t EnableRequests;   /*!< 已成功入队的使能指令次数。 */
  uint32_t EnableTimeouts;   /*!< 发出使能后 200 ms 内未确认成功的次数。 */
  uint32_t BlockMask;        /*!< 阻止运行的条件位图，定义见 Yaw 测试说明。 */
} Gimbal_YawStatusTypeDef;

extern volatile Gimbal_YawStatusTypeDef gimbal_yaw_status;

bool Gimbal_YawSelected(const RC_StateTypeDef *remote);
HAL_StatusTypeDef Gimbal_YawTestInit(CAN_HandleTypeDef *can);
void Gimbal_YawTestPoll(bool keyboardOverride);
void Gimbal_YawParseFeedback(CAN_HandleTypeDef *can, const CAN_RxHeaderTypeDef *header,
                             const uint8_t data[8]);

#endif /* GIMBAL_TEST_H */
