/**
  * @file    Yaw_Axis.c
  * @brief   底盘板 Yaw MIT 模式测试，右杆按给定角速度改变目标位置。
  */
#include "Gimbal/Yaw_Axis.h"
#include "DM_J4310_2EC_Driver.h"
#include "Common/CAN_Tx.h"
#include "Remote_Control_test.h"
#include "Board_Config.h"
#include "Remote_Control/OperatingMode.h"
#include <math.h>
#include <string.h>

#define YAW_MOTOR_ID          6U          /*!< 下板 CAN2 上 Yaw 电机的设备 ID。 */
#define YAW_MASTER_ID         6U          /*!< Yaw 电机反馈帧的 CAN 标准 ID，用于接收过滤。 */
#define YAW_MAX_RADPS         0.30f  /* 输出轴满杆速度，rad/s，同步带传动比 1:1。 */
#define YAW_DIRECTION        1.0f   /* 实车确认方向，反向时改为 -1.0f。 */
#define YAW_SEND_MS           10U         /*!< Yaw 控制帧的最短发送间隔（ms）。 */
#define YAW_FEEDBACK_MS      100U         /*!< Yaw 反馈和控制更新的有效时限（ms）。 */
#define YAW_ENABLE_MS        200U         /*!< 发出使能命令后等待 Yaw 电机确认的时限（ms）。 */
#define YAW_PARAMETER_MS     100U         /*!< 读取 Yaw 电机参数的最短请求间隔（ms）。 */
#define YAW_MIT_KP           1.0f   /* 首轮空载位置增益，随机构负载标定。 */
#define YAW_MIT_KD           0.1f   /* 首轮空载速度阻尼。 */
#define YAW_MODE_REGISTER   0x0AU         /*!< 达妙电机控制模式寄存器地址。 */
#define YAW_PMAX_REGISTER   0x15U         /*!< MIT 位置映射量程 PMAX 的寄存器地址。 */
#define YAW_VMAX_REGISTER   0x16U         /*!< MIT 速度映射量程 VMAX 的寄存器地址。 */
#define YAW_TMAX_REGISTER   0x17U         /*!< MIT 转矩映射量程 TMAX 的寄存器地址。 */

volatile Gimbal_YawStatusTypeDef gimbal_yaw_status;

static DMJ4310_HandleTypeDef yawMotor;
static TestCAN_TxTypeDef yawTx;
static uint32_t lastSendTick;
static uint32_t lastPollTick;
static uint32_t enableTick;
static uint8_t txTracked;
static uint8_t lastSpecial;
static Gimbal_YawPhase sentPhase;
static uint32_t lastParameterTick;
static uint32_t lastSetpointTick;
static const uint8_t parameterRegisters[] = {
  YAW_MODE_REGISTER, YAW_PMAX_REGISTER, YAW_VMAX_REGISTER, YAW_TMAX_REGISTER
};
static uint8_t nextParameter;


/** @brief 达妙浮点参数应答使用小端 32 位编码。 */
static float ReadFloat(const uint8_t data[4])
{
  uint32_t bits = (uint32_t)data[0] | ((uint32_t)data[1] << 8) |
      ((uint32_t)data[2] << 16) | ((uint32_t)data[3] << 24);
  float value;
  _Static_assert(sizeof(value) == sizeof(bits), "Expected 32-bit float");
  memcpy(&value, &bits, sizeof(value));
  return value;
}

/** @brief 独立初始化 Yaw 测试的 CAN2、接收过滤器与 FIFO0 中断。 */
HAL_StatusTypeDef Gimbal_YawTestInit(CAN_HandleTypeDef *can)
{
  if (can == NULL || yawMotor.CAN != NULL)
  {
    return HAL_ERROR;
  }
  DMJ4310_InitTypeDef DMJ4310_InitStructure;
  DMJ4310_StructInit(&DMJ4310_InitStructure);
  DMJ4310_InitStructure.CAN = can;
  DMJ4310_InitStructure.MotorID = YAW_MOTOR_ID;
  DMJ4310_InitStructure.MasterID = YAW_MASTER_ID;

  CAN_FilterTypeDef filter = {0};
  filter.FilterBank = 16U;
  filter.SlaveStartFilterBank = 14U;
  filter.FilterScale = CAN_FILTERSCALE_16BIT;
  filter.FilterMode = CAN_FILTERMODE_IDLIST;
  filter.FilterFIFOAssignment = CAN_FILTER_FIFO0;
  filter.FilterActivation = ENABLE;
  filter.FilterIdHigh = YAW_MASTER_ID << 5;
  filter.FilterIdLow = YAW_MASTER_ID << 5;
  filter.FilterMaskIdHigh = YAW_MASTER_ID << 5;
  filter.FilterMaskIdLow = YAW_MASTER_ID << 5;
  if (HAL_CAN_ConfigFilter(can, &filter) != HAL_OK ||
      DMJ4310_Init(&yawMotor, &DMJ4310_InitStructure) != HAL_OK)
  {
    return HAL_ERROR;
  }
  gimbal_yaw_status.SBPosition = ET08_SWITCH_UNKNOWN;
  lastPollTick = HAL_GetTick();
  return HAL_OK;
}

/** @brief 由底盘板唯一的 CAN2 FIFO0 回调分发达妙反馈。 */
void Gimbal_YawParseFeedback(CAN_HandleTypeDef *can, const CAN_RxHeaderTypeDef *header,
                             const uint8_t data[8])
{
  if (can != yawMotor.CAN || header->IDE != CAN_ID_STD ||
      header->RTR != CAN_RTR_DATA || header->DLC != 8U ||
      header->StdId != yawMotor.FeedbackID)
  {
    return;
  }
  /* 参数应答与运动反馈共用 Master ID，先按参数帧格式分发。 */
  if (data[0] == YAW_MOTOR_ID && data[1] == 0U && data[2] == 0x33U)
  {
    if (data[3] == YAW_MODE_REGISTER)
    {
      gimbal_yaw_status.MotorMode = (uint32_t)data[4] | ((uint32_t)data[5] << 8) |
          ((uint32_t)data[6] << 16) | ((uint32_t)data[7] << 24);
      gimbal_yaw_status.ModeReceived = 1U;
    }
    else if (data[3] >= YAW_PMAX_REGISTER && data[3] <= YAW_TMAX_REGISTER)
    {
      float maximum = ReadFloat(data + 4);
      bool valid = isfinite(maximum) && maximum > 0.0f;
      if (!valid)
      {
        maximum = 0.0f;
      }
      if (data[3] == YAW_PMAX_REGISTER)
      {
        gimbal_yaw_status.PositionMax = maximum;
        gimbal_yaw_status.PositionMaxReceived = valid;
      }
      else if (data[3] == YAW_VMAX_REGISTER)
      {
        gimbal_yaw_status.VelocityMax = maximum;
      }
      else
      {
        gimbal_yaw_status.TorqueMax = maximum;
      }
    }
    return;
  }
  if ((data[0] & 0x0FU) != YAW_MOTOR_ID)
  {
    return;
  }
  gimbal_yaw_status.State = data[0] >> 4;
  gimbal_yaw_status.PositionRaw = ((uint16_t)data[1] << 8) | data[2];
  gimbal_yaw_status.VelocityRaw = ((uint16_t)data[3] << 4) | (data[4] >> 4);
  gimbal_yaw_status.LastTick = HAL_GetTick();
  gimbal_yaw_status.Frames++;
}

static void Disarm(void)
{
  gimbal_yaw_status.Armed = 0U;
  gimbal_yaw_status.Phase = YAW_TEST_DISABLED;
  gimbal_yaw_status.TargetRadps = 0.0f;
  if (lastSpecial == 0U || lastSpecial == 0xFCU)
  {
    TestCAN_Abort(&yawTx);
  }
}

/** @brief 发送 MIT 给定或特殊指令，保留共用邮箱的完成跟踪。 */
static HAL_StatusTypeDef SendCommand(uint8_t special, float position, float rate,
                                     const DM_MITRangeTypeDef *range)
{
  CAN_TxHeaderTypeDef header = {0};
  uint8_t data[8] = {0};
  header.StdId = yawMotor.CommandID;
  header.IDE = CAN_ID_STD;
  header.RTR = CAN_RTR_DATA;
  header.DLC = 8U;
  if (special != 0U)
  {
    memset(data, 0xFF, sizeof(data));
    data[7] = special;
  }
  else
  {
    DM_MITCommandTypeDef command = {
      .PositionRad = position, .VelocityRadps = rate,
      .Kp = YAW_MIT_KP, .Kd = YAW_MIT_KD, .TorqueNm = 0.0f
    };
    if (!DM_EncodeMIT(range, &command, data))
    {
      return HAL_ERROR;
    }
  }
  HAL_StatusTypeDef result = TestCAN_Send(yawMotor.CAN, &header, data, &yawTx);
  if (result == HAL_OK)
  {
    txTracked = 1U;
    lastSpecial = special;
    gimbal_yaw_status.LastCommand = special;
    if (special == 0xFCU)
    {
      gimbal_yaw_status.EnableRequests++;
    }
    sentPhase = gimbal_yaw_status.Phase;
    lastSendTick = HAL_GetTick();
    gimbal_yaw_status.TargetRadps = rate;
    if (special == 0U)
    {
      gimbal_yaw_status.TargetRad = position;
      lastSetpointTick = lastSendTick;
    }
  }
  return result;
}

/** @brief 只读轮询 CTRL_MODE、PMAX、VMAX、TMAX，参数帧应答不作为运动反馈计数。 */
static HAL_StatusTypeDef ReadParameter(void)
{
  CAN_TxHeaderTypeDef header = {.StdId = 0x7FFU, .IDE = CAN_ID_STD,
      .RTR = CAN_RTR_DATA, .DLC = 4U};
  uint8_t data[8] = {YAW_MOTOR_ID, 0U, 0x33U, parameterRegisters[nextParameter], 0U, 0U, 0U, 0U};
  HAL_StatusTypeDef result = TestCAN_Send(yawMotor.CAN, &header, data, &yawTx);
  if (result == HAL_OK)
  {
    txTracked = 1U;
    lastSpecial = 0x33U;
    gimbal_yaw_status.LastCommand = 0x33U;
    sentPhase = YAW_TEST_DISABLED;
    lastParameterTick = lastSendTick = HAL_GetTick();
    nextParameter = (nextParameter + 1U) % sizeof(parameterRegisters);
  }
  return result;
}

/** @brief 接收完成结果，将当前位置写入驱动器后才允许发送使能。 */
static void ObserveTx(void)
{
  TestCAN_TxPoll();
  if (!txTracked || yawTx.Pending)
  {
    return;
  }
  txTracked = 0U;
  if ((yawTx.Flags & CAN_TSR_TXOK0) == 0U)
  {
    gimbal_yaw_status.TxFailed++;
    Disarm();
    return;
  }
  gimbal_yaw_status.TxOK++;
  if (sentPhase == YAW_TEST_ALIGN_POSITION &&
      gimbal_yaw_status.Phase == YAW_TEST_ALIGN_POSITION)
  {
    gimbal_yaw_status.Phase = YAW_TEST_ENABLE;
  }
}

/** @brief 右杆形成目标角度变化率，回中保持角度，超时或急停时失能。 */
void Gimbal_YawTestPoll(bool keyboardOverride)
{
  if (yawMotor.CAN == NULL)
  {
    return;
  }
  ObserveTx();
  uint32_t now = HAL_GetTick();
  uint32_t elapsed = now - lastPollTick;
  lastPollTick = now;
  RemoteControlTest_InputTypeDef input;
  bool remoteOnline = RemoteControlTest_Read(&input);
  uint32_t mask = __get_PRIMASK();
  __disable_irq();
  uint32_t frames = gimbal_yaw_status.Frames;
  uint32_t feedbackTick = gimbal_yaw_status.LastTick;
  bool online = frames != 0U && now - feedbackTick <= YAW_FEEDBACK_MS;
  if (gimbal_yaw_status.Online && !online)
  {
    /* 驱动器重新上电后，按新读回的模式和量程重新接管。 */
    gimbal_yaw_status.ModeReceived = 0U;
    gimbal_yaw_status.PositionMaxReceived = 0U;
    gimbal_yaw_status.PositionMax = 0.0f;
    gimbal_yaw_status.VelocityMax = 0.0f;
    gimbal_yaw_status.TorqueMax = 0.0f;
    nextParameter = 0U;
  }
  uint8_t state = gimbal_yaw_status.State;
  uint16_t positionRaw = gimbal_yaw_status.PositionRaw;
  DM_MITRangeTypeDef range = {
    .PositionMaxRad = gimbal_yaw_status.PositionMax,
    .VelocityMaxRadps = gimbal_yaw_status.VelocityMax,
    .TorqueMaxNm = gimbal_yaw_status.TorqueMax
  };
  bool modeReceived = gimbal_yaw_status.ModeReceived;
  uint32_t motorMode = gimbal_yaw_status.MotorMode;
  bool parametersReady = modeReceived && motorMode == DM_MODE_MIT &&
      range.PositionMaxRad > 0.0f && range.VelocityMaxRadps > 0.0f && range.TorqueMaxNm > 0.0f;
  __set_PRIMASK(mask);

  uint8_t combined = input.Receiver.Input.ET08.SaSb;
  const Lower_ControlTypeDef *control = LowerControl_Read();
  bool selected = LowerMode_Allows(LOWER_YAW);
  int raw = input.Receiver.Input.ET08.RightX;
  bool centred = control->Yaw == 0.0f;
  float measuredPosition = ((float)positionRaw / 65535.0f * 2.0f - 1.0f) * range.PositionMaxRad;
  gimbal_yaw_status.PositionRad = measuredPosition;
  gimbal_yaw_status.ParametersReady = parametersReady;
  gimbal_yaw_status.Selected = selected;
  gimbal_yaw_status.Online = online;
  gimbal_yaw_status.RemoteOnline = remoteOnline;
  gimbal_yaw_status.SwitchCombined = combined;
  gimbal_yaw_status.SwitchRaw = input.Receiver.Input.ET08.Raw[4];
  gimbal_yaw_status.TxPending = yawTx.Pending;
  gimbal_yaw_status.RightX = raw;
  gimbal_yaw_status.SBPosition = input.SB;

  uint32_t blocked = 0U;
  if (!remoteOnline) blocked |= 0x001U;
  if (!selected) blocked |= 0x002U;
  if (!online) blocked |= 0x004U;
  if (!modeReceived) blocked |= 0x008U;
  else if (motorMode != DM_MODE_MIT) blocked |= 0x010U;
  if (range.PositionMaxRad <= 0.0f) blocked |= 0x020U;
  if (range.VelocityMaxRadps <= 0.0f) blocked |= 0x400U;
  if (range.TorqueMaxNm <= 0.0f) blocked |= 0x800U;
  if (state > 1U) blocked |= 0x040U;
  if (keyboardOverride) blocked |= 0x080U;
  if (elapsed > YAW_FEEDBACK_MS) blocked |= 0x100U;
  gimbal_yaw_status.BlockMask = blocked;

  if (blocked != 0U)
  {
    Disarm();
  }
  else if (gimbal_yaw_status.Phase == YAW_TEST_DISABLED)
  {
    if (centred && state == 0U)
    {
      gimbal_yaw_status.Armed = 1U;
    }
    if (gimbal_yaw_status.Armed && !centred && state == 0U)
    {
      gimbal_yaw_status.TargetRad = measuredPosition;
      gimbal_yaw_status.Phase = YAW_TEST_ALIGN_POSITION;
    }
  }
  else if (gimbal_yaw_status.Phase == YAW_TEST_WAIT_ENABLE)
  {
    if (state == 1U)
    {
      gimbal_yaw_status.Phase = YAW_TEST_RUNNING;
      gimbal_yaw_status.TargetRad = measuredPosition;
      lastSetpointTick = now;
    }
    else if (now - enableTick >= YAW_ENABLE_MS)
    {
      gimbal_yaw_status.EnableTimeouts++;
      Disarm();
    }
  }
  else if (gimbal_yaw_status.Phase == YAW_TEST_RUNNING && state != 1U)
  {
    Disarm();
  }

  if (gimbal_yaw_status.Phase == YAW_TEST_DISABLED && !gimbal_yaw_status.Armed)
  {
    gimbal_yaw_status.BlockMask |= 0x200U;
  }

  if (yawTx.Pending || now - lastSendTick < YAW_SEND_MS)
  {
    return;
  }

  if (!parametersReady && now - lastParameterTick >= YAW_PARAMETER_MS && !txTracked)
  {
    HAL_StatusTypeDef parameterResult = ReadParameter();
    if (parameterResult != HAL_OK && parameterResult != HAL_BUSY)
    {
      gimbal_yaw_status.TxFailed++;
    }
    return;
  }

  float position = gimbal_yaw_status.TargetRad;
  float rate = 0.0f;
  uint8_t command = 0U;
  if (gimbal_yaw_status.Phase == YAW_TEST_DISABLED)
  {
    command = 0xFDU;
  }
  else if (gimbal_yaw_status.Phase == YAW_TEST_ENABLE)
  {
    command = 0xFCU;
  }
  else if (gimbal_yaw_status.Phase == YAW_TEST_RUNNING && !centred)
  {
    rate = control->Yaw * fminf(YAW_MAX_RADPS, range.VelocityMaxRadps) * YAW_DIRECTION;
    uint32_t stepMs = now - lastSetpointTick;
    if (stepMs > YAW_SEND_MS)
    {
      stepMs = YAW_SEND_MS;
    }
    position += rate * (float)stepMs * 0.001f;
    if (position >= range.PositionMaxRad || position <= -range.PositionMaxRad)
    {
      position = fminf(range.PositionMaxRad, fmaxf(-range.PositionMaxRad, position));
      rate = 0.0f;
    }
  }
  HAL_StatusTypeDef result = SendCommand(command, position, rate, &range);
  if (result == HAL_OK && command == 0xFCU)
  {
    gimbal_yaw_status.Phase = YAW_TEST_WAIT_ENABLE;
    enableTick = now;
  }
  else if (result != HAL_OK && result != HAL_BUSY)
  {
    gimbal_yaw_status.TxFailed++;
    Disarm();
  }
}
