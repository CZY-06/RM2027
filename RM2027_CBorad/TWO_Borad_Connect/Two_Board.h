/**
  * @file    Two_Board.h
  * @brief   上下 C 板 CAN1 控制意图与通信状态。
  */
#ifndef TWO_BOARD_H
#define TWO_BOARD_H                       /*!< 防止重复包含 Two_Board.h。 */

#include "stm32f4xx_hal.h"
#include <stdbool.h>

#define TWO_BOARD_CONTROL_ID 0x100U       /*!< 下板控制意图标准帧 ID。 */
#define TWO_BOARD_FRICTION_TELEMETRY_ID 0x102U /*!< 上板摩擦轮转速、电流遥测帧 ID。 */

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
  TWO_BOARD_LOWER = 1,
  TWO_BOARD_UPPER = 2
} TwoBoard_RoleTypeDef;

typedef enum
{
  TWO_BOARD_FOLD_NONE,
  TWO_BOARD_FOLD_DOWN,
  TWO_BOARD_FOLD_UP
} TwoBoard_FoldTypeDef;

typedef struct
{
  CAN_HandleTypeDef *CAN;      /*!< 两块板互连的 CAN1。 */
  TwoBoard_RoleTypeDef Role;   /*!< 本板角色。 */
  uint32_t TimeoutMs;          /*!< 对端报文有效时间，默认 100 ms。 */
} TwoBoard_InitTypeDef;

typedef struct
{
  bool Enabled;               /*!< 下板输入来源已就绪且无急停。 */
  bool PitchEnabled;          /*!< 上板已升起且允许俯仰控制。 */
  bool FrictionEnabled;       /*!< B 中位且实际已升起时的摩擦轮请求。 */
  int16_t PitchPermille;       /*!< 右杆纵向比例，-1000 至 1000。 */
  TwoBoard_FoldTypeDef Fold;   /*!< D 下位折叠、上位升起，无请求为 NONE。 */
  uint8_t FeedCount;           /*!< 1 球或 4 球请求，动作执行待标定。 */
  uint8_t Source;              /*!< 0 禁控、1 遥控、2 键盘。 */
} TwoBoard_CommandTypeDef;

typedef struct
{
  bool Raised;             /*!< 已根据实测限位确认升起完成。 */
  bool FrictionReady;      /*!< 已根据实测转速确认摩擦轮就绪。 */
  uint8_t MotorMask;       /*!< 折叠、俯仰、右轮、左轮分别对应位 0 至 3。 */
} TwoBoard_StatusTypeDef;

/** 下板保存的颈部只读遥测，状态和诊断来自不同周期的 CAN 帧。 */
typedef struct
{
  bool StatusValid, DiagnosticValid;                       /*!< 对应报文已收到且读取时仍新鲜。 */
  uint32_t StatusTick, DiagnosticTick;                     /*!< 对应报文接收时刻，ms。 */
  uint8_t Phase, Flags, Fault;                             /*!< 颈部阶段、状态位、首次故障码。 */
  float MeasuredRad, TargetRad, VelocityRadps;              /*!< 实测位置、目标位置和目标速度。 */
  uint16_t BusReceived, BusLastID;                          /*!< 上板 CAN2 接收计数与最近帧 ID。 */
  uint8_t BusLastData0, BusLastData1, BusEsr;               /*!< 最近帧前两字节和错误寄存器低字节。 */
} TwoBoard_FoldTelemetryTypeDef;

typedef struct
{
  bool Valid;               /*!< 收到过摩擦轮观测帧。 */
  uint32_t LastRxTick;      /*!< 最近观测帧接收时刻，ms。 */
  int16_t RightRPM;         /*!< 右摩擦轮反馈 rpm。 */
  int16_t LeftRPM;          /*!< 左摩擦轮反馈 rpm。 */
  int16_t RightCurrent;     /*!< 右摩擦轮反馈电流原始值。 */
  int16_t LeftCurrent;      /*!< 左摩擦轮反馈电流原始值。 */
} TwoBoard_FrictionTelemetryTypeDef;

typedef struct
{
  TwoBoard_FoldTelemetryTypeDef FoldTelemetry;
  TwoBoard_FrictionTelemetryTypeDef FrictionTelemetry;
  bool SharedRx;                         /*!< 由上板共用 FIFO 分发器提交帧。 */
  TwoBoard_InitTypeDef Init;
  TwoBoard_CommandTypeDef Command; /*!< 本地下发或接收到的意图。 */
  uint32_t LastRxTick;
  uint32_t LastTxTick;
  uint32_t ReceivedFrames;
  uint32_t QueuedFrames;
  uint32_t TxErrors;
  TwoBoard_StatusTypeDef LocalStatus; /*!< 本板实际状态，初始均为 false/0。 */
  TwoBoard_StatusTypeDef PeerStatus;  /*!< 对端实际状态，使用前应检查在线。 */
  uint8_t PeerMotorMask;        /*!< 上板报告的在线位图。当前上板未采样时为 0。 */
  uint8_t Sequence;
} TwoBoard_HandleTypeDef;

void TwoBoard_StructInit(TwoBoard_InitTypeDef *config);
HAL_StatusTypeDef TwoBoard_Init(TwoBoard_HandleTypeDef *handle,
                                const TwoBoard_InitTypeDef *config);
HAL_StatusTypeDef TwoBoard_SetCommand(TwoBoard_HandleTypeDef *handle,
                                      const TwoBoard_CommandTypeDef *command);
void TwoBoard_Poll(TwoBoard_HandleTypeDef *handle);
HAL_StatusTypeDef TwoBoard_Attach(TwoBoard_HandleTypeDef *handle, const TwoBoard_InitTypeDef *config);
bool TwoBoard_ReceiveFrame(TwoBoard_HandleTypeDef *handle, const CAN_RxHeaderTypeDef *header,
                           const uint8_t data[8]);
bool TwoBoard_ReadFrictionTelemetry(const TwoBoard_HandleTypeDef *handle,
                                    TwoBoard_FrictionTelemetryTypeDef *telemetry);
HAL_StatusTypeDef TwoBoard_SetStatus(TwoBoard_HandleTypeDef *handle,
                                     const TwoBoard_StatusTypeDef *status);
bool TwoBoard_ReadStatus(const TwoBoard_HandleTypeDef *handle, TwoBoard_StatusTypeDef *status);
void TwoBoard_ReadFoldTelemetry(const TwoBoard_HandleTypeDef *handle, TwoBoard_FoldTelemetryTypeDef *out);
bool TwoBoard_Online(const TwoBoard_HandleTypeDef *handle);
bool TwoBoard_ReadCommand(const TwoBoard_HandleTypeDef *handle,
                           TwoBoard_CommandTypeDef *command);

#ifdef __cplusplus
}
#endif
#endif /* TWO_BOARD_H */
