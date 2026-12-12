/**
  * @file    yaw_test.c
  * @brief   底盘板 Yaw 位置速度模式测试，右杆改变位置目标并限定速度。
  */
#include "gimbal_test.h"
#include "DM_J4310_2EC_Driver.h"
#include "can_test_tx.h"
#include <math.h>
#include <string.h>

#define YAW_MOTOR_ID          6U
#define YAW_MASTER_ID         6U
#define YAW_MAX_RADPS         0.30f  /* 输出轴满杆速度，rad/s，同步带传动比 1:1。 */
#define YAW_DIRECTION        1.0f   /* 实车确认方向，反向时改为 -1.0f。 */
#define YAW_DEADBAND          60
#define YAW_FULL_SCALE       660
#define YAW_SEND_MS           10U
#define YAW_FEEDBACK_MS      100U
#define YAW_ENABLE_MS        200U
#define YAW_PARAMETER_MS     100U
#define YAW_POSITION_MODE      2U
#define YAW_MODE_REGISTER   0x0AU
#define YAW_PMAX_REGISTER   0x15U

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
static uint8_t nextRegister = YAW_MODE_REGISTER;

/** @brief 达妙参数和浮点给定使用小端 32 位编码。 */
static float ReadFloat(const uint8_t data[4])
{
  uint32_t bits = (uint32_t)data[0] | ((uint32_t)data[1] << 8) |
      ((uint32_t)data[2] << 16) | ((uint32_t)data[3] << 24);
  float value;
  _Static_assert(sizeof(value) == sizeof(bits), "Expected 32-bit float");
  memcpy(&value, &bits, sizeof(value));
  return value;
}

static void WriteFloat(uint8_t data[4], float value)
{
  uint32_t bits;
  memcpy(&bits, &value, sizeof(bits));
  for (uint8_t i = 0U; i < 4U; i++)
  {
    data[i] = (uint8_t)(bits >> (8U * i));
  }
}

/** @brief 旧队 ET08 布局中，组合档位 0、3 均表示 SB 上档。 */
bool Gimbal_YawSelected(const RC_StateTypeDef *remote)
{
  return remote != NULL && remote->Protocol == RC_ET08 &&
      (remote->Input.ET08.SaSb == 0U || remote->Input.ET08.SaSb == 3U);
}

/** @brief CAN2 由底盘测试统一启动，本入口增加 Yaw 的反馈过滤。 */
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
      DMJ4310_PositionVelocityInit(&yawMotor, &DMJ4310_InitStructure) != HAL_OK)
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
    else if (data[3] == YAW_PMAX_REGISTER)
    {
      float maximum = ReadFloat(data + 4);
      gimbal_yaw_status.PositionMaxReceived = isfinite(maximum) && maximum > 0.0f;
      if (gimbal_yaw_status.PositionMaxReceived)
      {
        gimbal_yaw_status.PositionMax = maximum;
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

/** @brief 发送位置与限速，或同一位置速度模式地址上的使能、失能指令。 */
static HAL_StatusTypeDef SendCommand(uint8_t special, float position, float rate)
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
    WriteFloat(data, position);
    WriteFloat(data + 4, YAW_MAX_RADPS);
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

/** @brief 只读查询模式和位置映射范围，参数帧应答不作为运动反馈计数。 */
static HAL_StatusTypeDef ReadParameter(void)
{
  CAN_TxHeaderTypeDef header = {.StdId = 0x7FFU, .IDE = CAN_ID_STD,
      .RTR = CAN_RTR_DATA, .DLC = 4U};
  uint8_t data[8] = {YAW_MOTOR_ID, 0U, 0x33U, nextRegister, 0U, 0U, 0U, 0U};
  HAL_StatusTypeDef result = TestCAN_Send(yawMotor.CAN, &header, data, &yawTx);
  if (result == HAL_OK)
  {
    txTracked = 1U;
    lastSpecial = 0x33U;
    gimbal_yaw_status.LastCommand = 0x33U;
    sentPhase = YAW_TEST_DISABLED;
    lastParameterTick = lastSendTick = HAL_GetTick();
    nextRegister = nextRegister == YAW_MODE_REGISTER ? YAW_PMAX_REGISTER : YAW_MODE_REGISTER;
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
  RC_StateTypeDef remote = {0};
  bool remoteOnline = RC_Read(&remote);
  uint32_t mask = __get_PRIMASK();
  __disable_irq();
  uint32_t frames = gimbal_yaw_status.Frames;
  uint32_t feedbackTick = gimbal_yaw_status.LastTick;
  uint8_t state = gimbal_yaw_status.State;
  uint16_t positionRaw = gimbal_yaw_status.PositionRaw;
  float positionMax = gimbal_yaw_status.PositionMax;
  bool parametersReady = gimbal_yaw_status.ModeReceived &&
      gimbal_yaw_status.MotorMode == YAW_POSITION_MODE &&
      gimbal_yaw_status.PositionMaxReceived;
  __set_PRIMASK(mask);

  uint8_t combined = remote.Input.ET08.SaSb;
  bool selected = Gimbal_YawSelected(&remote);
  int raw = remote.Input.ET08.RightX;
  int magnitude = raw < 0 ? -raw : raw;
  bool centred = magnitude <= YAW_DEADBAND;
  bool online = frames != 0U && now - feedbackTick <= YAW_FEEDBACK_MS;
  float measuredPosition = ((float)positionRaw / 65535.0f * 2.0f - 1.0f) * positionMax;
  gimbal_yaw_status.PositionRad = measuredPosition;
  gimbal_yaw_status.ParametersReady = parametersReady;
  gimbal_yaw_status.Selected = selected;
  gimbal_yaw_status.Online = online;
  gimbal_yaw_status.RemoteOnline = remoteOnline;
  gimbal_yaw_status.SwitchCombined = combined;
  gimbal_yaw_status.SwitchRaw = remote.Input.ET08.Raw[4];
  gimbal_yaw_status.TxPending = yawTx.Pending;
  gimbal_yaw_status.RightX = raw;
  gimbal_yaw_status.SBPosition = remote.Protocol == RC_ET08 && combined <= 5U ?
      combined % 3U : ET08_SWITCH_UNKNOWN;

  uint32_t blocked = 0U;
  if (!remoteOnline) blocked |= 0x001U;
  if (!selected) blocked |= 0x002U;
  if (!online) blocked |= 0x004U;
  if (!gimbal_yaw_status.ModeReceived) blocked |= 0x008U;
  else if (gimbal_yaw_status.MotorMode != YAW_POSITION_MODE) blocked |= 0x010U;
  if (!gimbal_yaw_status.PositionMaxReceived) blocked |= 0x020U;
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
    if (magnitude > YAW_FULL_SCALE) magnitude = YAW_FULL_SCALE;
    rate = (float)(magnitude - YAW_DEADBAND) /
        (YAW_FULL_SCALE - YAW_DEADBAND) * YAW_MAX_RADPS * YAW_DIRECTION;
    if (raw < 0) rate = -rate;
    position += rate * (float)(now - lastSetpointTick) * 0.001f;
    if (position > positionMax) position = positionMax;
    if (position < -positionMax) position = -positionMax;
  }
  HAL_StatusTypeDef result = SendCommand(command, position, rate);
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
