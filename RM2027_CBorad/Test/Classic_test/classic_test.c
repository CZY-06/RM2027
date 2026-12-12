/**
  * @file    classic_test.c
  * @brief   CAN2 四轮速度闭环与遥控、键盘控制仲裁。
  */
#include "classic_test.h"
#include "Board_Config.h"
#include "3508_Driver.h"
#include "OmniWheel.h"
#include "RC_Control.h"
#include "Chassis_SpeedControl.h"
#include "gimbal_test.h"
#include "can_test_tx.h"
#include <math.h>
#include <string.h>

#define CONTROL_MS      10U
#define MAX_AGE_MS      50U
#define RUN_MS         500U     /* 单轮诊断持续时间，四轮驾驶按持续输入运行。 */
#define TARGET_MPS       1.00f  /* 键盘平移速度及遥控器满杆平移速度，m/s。 */
#define TARGET_YAW_RADPS 3.00f  /* 键盘旋转速度及遥控器满杆旋转速度，rad/s。 */
#define STICK_DEADBAND    60    /* 覆盖当前 ET08 摇杆中位偏差，原始中心化单位。 */
#define SINGLE_WHEEL_CURRENT 900.0f  /* 保留的单轮诊断给定，正式驾驶使用独立速度 PI。 */

#define VOFA_CHANNEL_COUNT 14U
#define VOFA_SAMPLE_MS     10U
#define VOFA_MOTOR_INDEX    0U  /* 0 右前，1 左前，2 左后，3 右后。 */

_Static_assert(sizeof(float) == 4U, "JustFloat requires 32-bit float");
_Static_assert(VOFA_MOTOR_INDEX < 4U, "Invalid wheel index");

volatile Classic_StatusTypeDef classic_status;
volatile uint8_t classic_request;

static CAN_HandleTypeDef *testCAN;
static M3508_HandleTypeDef wheels[4];
static Chassis_SpeedControl_HandleTypeDef speedControllers[4];
static uint32_t lastPoll;
static uint32_t startTick;
static TestCAN_TxTypeDef wheelTx;
static uint8_t txTracked;
static uint8_t stopPending;

/* ID 顺序：右前、左前、左后、右后。正转对应逆时针切向为 +1。 */
static const int8_t wheelDirection[4] = {1, 1, 1, 1};
static uint8_t serialKey;
static uint32_t lastKeyTick;
static uint8_t waitForRelease;

static uint8_t keyboardStop;

/** @brief 云台测试复用键控优先级，串口急停同时抑制底盘和 Yaw。 */
bool Classic_TestKeyboardOverride(void)
{
  return keyboardStop || serialKey || classic_status.ActiveID != 0U;
}

static void PollKeyboard(void)
{
  uint32_t status = USART1->SR;
  if ((status & (USART_SR_RXNE | USART_SR_ORE | USART_SR_FE | USART_SR_NE)) == 0U)
  {
    return;
  }
  uint8_t key = (uint8_t)USART1->DR;
  classic_status.KeyboardRxCount++;
  classic_status.KeyboardLastRx = key;
  if (status & (USART_SR_ORE | USART_SR_FE | USART_SR_NE))
  {
    classic_status.KeyboardRxErrors++;
    serialKey = 0U;
    waitForRelease = 1U;
    return;
  }
  if (key == '!')
  {
    keyboardStop = 1U;
    classic_request = 255U;
    serialKey = 0U;
    return;
  }
  /* 网页按钮只发送一次 '1'，固件自动在 500 ms 后结束右前轮测试。 */
  if (key == '1' && !keyboardStop && !waitForRelease && !serialKey)
  {
    classic_request = 1U;
    return;
  }
  if (key == 'x')
  {
    serialKey = 0U;
    waitForRelease = 0U;
    keyboardStop = 0U;
  }
  else if (!keyboardStop && !waitForRelease && (key == 'w' || key == 's' || key == 'a' ||
                               key == 'd' || key == 'q' || key == 'e'))
  {
    serialKey = key;
    lastKeyTick = HAL_GetTick();
  }
}

static ChassisVelocity_TypeDef KeyboardVelocity(uint8_t key)
{
  ChassisVelocity_TypeDef velocity = {0};
  switch (key)
  {
    case 'w': velocity.ForwardMps = TARGET_MPS; break;
    case 's': velocity.ForwardMps = -TARGET_MPS; break;
    case 'a': velocity.LeftMps = TARGET_MPS; break;
    case 'd': velocity.LeftMps = -TARGET_MPS; break;
    case 'q': velocity.YawRadps = TARGET_YAW_RADPS; break;
    case 'e': velocity.YawRadps = -TARGET_YAW_RADPS; break;
  }
  return velocity;
}

/* 原始中心化值在死区内归零，剩余行程线性映射到 [-1, 1]。 */
static float StickFraction(int16_t raw)
{
  int magnitude = raw < 0 ? -(int)raw : raw;
  if (magnitude <= STICK_DEADBAND) return 0.0f;
  if (magnitude > 660) magnitude = 660;
  float fraction = (float)(magnitude - STICK_DEADBAND) / (660 - STICK_DEADBAND);
  return raw < 0 ? -fraction : fraction;
}

static ChassisVelocity_TypeDef RemoteVelocity(const RC_StateTypeDef *rc)
{
  static bool previousYawSelection;
  static bool waitForRightCentre;
  float forward, left, yaw;
  if (rc->Protocol == RC_DT7)
  {
    forward = StickFraction(rc->Input.DT7.LeftY);
    left = -StickFraction(rc->Input.DT7.LeftX);
    yaw = -StickFraction(rc->Input.DT7.RightX);
  }
  else
  {
    /* RF206S：三轴方向按当前 ET08 实车反馈映射为底盘请求。 */
    forward = StickFraction(rc->Input.ET08.LeftY);
    left = StickFraction(rc->Input.ET08.LeftX);
    yaw = StickFraction(rc->Input.ET08.RightX);
    bool yawSelected = Gimbal_YawSelected(rc);
    if (yawSelected != previousYawSelection)
    {
      waitForRightCentre = true;
      previousYawSelection = yawSelected;
    }
    if (yaw == 0.0f)
    {
      waitForRightCentre = false;
    }
    /* SB 上档把右杆交给云台，切回底盘后右杆回中再恢复旋转。 */
    if (yawSelected || waitForRightCentre || rc->Input.ET08.SaSb > 5U)
    {
      yaw = 0.0f;
    }
  }
  float norm = sqrtf(forward * forward + left * left);
  if (norm > 1.0f)
  {
    forward /= norm;
    left /= norm;
  }
  return (ChassisVelocity_TypeDef){forward * TARGET_MPS, left * TARGET_MPS, yaw * TARGET_YAW_RADPS};
}

/**
  * @brief  建立 ID 1 至 4 的底盘实例并监听标准数据帧 0x201 至 0x205。
  * @param  can 已执行 MX_CAN2_Init 的 CAN2 句柄。
  * @retval HAL_OK 初始化完成，其他值表示配置失败。
  */
HAL_StatusTypeDef Classic_TestInit(CAN_HandleTypeDef *can)
{
  if (can == NULL || testCAN != NULL)
  {
    return HAL_ERROR;
  }
  Chassis_SpeedControl_InitTypeDef Chassis_SpeedControl_InitStructure;
  Chassis_SpeedControl_StructInit(&Chassis_SpeedControl_InitStructure);
  for (uint8_t i = 0; i < 4U; i++)
  {
    M3508_InitTypeDef M3508_InitStructure = {.CAN = can, .MotorID = i + 1U};
    if (M3508_Init(&wheels[i], &M3508_InitStructure) != HAL_OK ||
        !Chassis_SpeedControl_Init(&speedControllers[i], &Chassis_SpeedControl_InitStructure))
    {
      return HAL_ERROR;
    }
  }

  /* 16 位列表过滤，每个 bank 可放四个标准数据帧 ID。 */
  CAN_FilterTypeDef f = {0};
  f.FilterScale = CAN_FILTERSCALE_16BIT;
  f.FilterMode = CAN_FILTERMODE_IDLIST;
  f.FilterFIFOAssignment = CAN_FILTER_FIFO0;
  f.FilterActivation = ENABLE;
  f.FilterBank = 14U;
  f.SlaveStartFilterBank = 14U;
  f.FilterIdHigh = wheels[0].FeedbackID << 5;
  f.FilterIdLow = wheels[1].FeedbackID << 5;
  f.FilterMaskIdHigh = wheels[2].FeedbackID << 5;
  f.FilterMaskIdLow = wheels[3].FeedbackID << 5;
  if (HAL_CAN_ConfigFilter(can, &f) != HAL_OK)
  {
    return HAL_ERROR;
  }
  f.FilterBank = 15U;
  f.FilterIdHigh = f.FilterIdLow = f.FilterMaskIdHigh = f.FilterMaskIdLow = 0x205U << 5;
  if (HAL_CAN_ConfigFilter(can, &f) != HAL_OK || HAL_CAN_Start(can) != HAL_OK)
  {
    return HAL_ERROR;
  }
  testCAN = can;
  if (HAL_CAN_ActivateNotification(can, CAN_IT_RX_FIFO0_MSG_PENDING) != HAL_OK)
  {
    testCAN = NULL;
    (void)HAL_CAN_Stop(can);
    return HAL_ERROR;
  }
  return HAL_OK;
}

/** @brief 将 FIFO0 中的转子反馈按电调 ID 保存。 */
#if RM2027_BOARD_ROLE == RM2027_ROLE_LOWER
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *can)
{
  CAN_RxHeaderTypeDef h;
  uint8_t data[8];
  if (can != testCAN)
  {
    return;
  }
  while (HAL_CAN_GetRxFifoFillLevel(can, CAN_RX_FIFO0) != 0U)
  {
    if (HAL_CAN_GetRxMessage(can, CAN_RX_FIFO0, &h, data) != HAL_OK)
    {
      break;
    }
    Gimbal_YawParseFeedback(can, &h, data);
    if (h.IDE == CAN_ID_STD && h.RTR == CAN_RTR_DATA && h.DLC == 8U &&
        h.StdId >= 0x201U && h.StdId <= 0x205U)
    {
      volatile Classic_FeedbackTypeDef *fb = &classic_status.Feedback[h.StdId - 0x201U];
      fb->RotorAngle = ((uint16_t)data[0] << 8) | data[1];
      fb->RotorRPM = (int16_t)(((uint16_t)data[2] << 8) | data[3]);
      fb->CurrentRaw = (int16_t)(((uint16_t)data[4] << 8) | data[5]);
      fb->LastTick = HAL_GetTick();
      fb->Frames++;
    }
  }
}
#endif

/* 共用发送层保存各模块自己的完成结果，Yaw 帧不会覆盖底盘停车确认。 */
static void ObserveTxResults(void)
{
  TestCAN_TxPoll();
  if (txTracked && !wheelTx.Pending)
  {
    uint32_t flags = wheelTx.Flags;
    if (flags & CAN_TSR_TXOK0) classic_status.TxOK++;
    if (flags & CAN_TSR_ALST0) classic_status.TxArbitrationLost++;
    if (flags & CAN_TSR_TERR0) classic_status.TxBusError++;
    txTracked = 0U;
  }
}

/** @brief 按电调 ID 顺序写入四轮电流给定。 */
static HAL_StatusTypeDef SendGroup(const int16_t current[4])
{
  CAN_TxHeaderTypeDef header = {.StdId = wheels[0].CommandID, .IDE = CAN_ID_STD,
                                 .RTR = CAN_RTR_DATA, .DLC = 8U};
  uint8_t data[8] = {0};
  for (uint8_t i = 0U; i < 4U; i++)
  {
    uint8_t offset = wheels[i].CommandOffset;
    data[offset] = (uint16_t)current[i] >> 8;
    data[offset + 1U] = (uint8_t)current[i];
  }
  HAL_StatusTypeDef status = TestCAN_Send(testCAN, &header, data, &wheelTx);
  if (status == HAL_OK)
  {
    for (uint8_t i = 0U; i < 4U; i++) classic_status.QueuedCurrent[i] = current[i];
    txTracked = 1U;
    classic_status.TxQueued++;
  }
  else if (status != HAL_BUSY)
  {
    classic_status.TxFailed++;
  }
  return status;
}

/** @brief 主循环运行四轮速度闭环，断反馈后发送零电流。 */
void Classic_TestPoll(void)
{
  if (testCAN == NULL) return;
  ObserveTxResults();
  PollKeyboard();
  if (HAL_GetTick() - lastPoll < CONTROL_MS)
  {
    return;
  }
  int16_t rpm[5];
  int16_t feedbackCurrent[5];
  uint8_t online = 0U;
  uint32_t mask = __get_PRIMASK();
  __disable_irq();
  uint32_t now = HAL_GetTick();
  uint8_t request = classic_request;
  classic_request = 0U;
  for (uint8_t i = 0; i < 5U; i++)
  {
    rpm[i] = classic_status.Feedback[i].RotorRPM;
    feedbackCurrent[i] = classic_status.Feedback[i].CurrentRaw;
    if (classic_status.Feedback[i].Frames != 0U &&
        now - classic_status.Feedback[i].LastTick <= MAX_AGE_MS)
    {
      online |= 1U << i;
    }
  }
  __set_PRIMASK(mask);

  uint32_t elapsed = now - lastPoll;
  lastPoll = now;
  classic_status.OnlineMask = online;
  classic_status.CanESR = testCAN->Instance->ESR;
  const float metresPerRotorRPM = 6.28318531f * CLASSIC_WHEEL_RADIUS_M / (60.0f * CLASSIC_REDUCTION);
  for (uint8_t i = 0; i < 4U; i++)
  {
    classic_status.WheelMps[i] = rpm[i] * metresPerRotorRPM;
  }

  Classic_ControlSource previous = classic_status.Source;
  /* 连同结束时的最后一份采样保存峰值，测试结束后仍可从网页读取。 */
  if (previous == CLASSIC_SINGLE_WHEEL)
  {
    uint8_t index = classic_status.SingleTest.MotorID - 1U;
    int speed = rpm[index];
    int current = feedbackCurrent[index];
    uint32_t absoluteSpeed = speed < 0 ? (uint32_t)-speed : (uint32_t)speed;
    uint32_t absoluteCurrent = current < 0 ? (uint32_t)-current : (uint32_t)current;
    if (absoluteSpeed > classic_status.SingleTest.PeakRPM)
    {
      classic_status.SingleTest.PeakRPM = absoluteSpeed;
    }
    if (absoluteCurrent > classic_status.SingleTest.PeakCurrent)
    {
      classic_status.SingleTest.PeakCurrent = absoluteCurrent;
    }
  }
  bool unhealthy = elapsed > MAX_AGE_MS || (online & 0x0FU) != 0x0FU;
  bool halt = unhealthy || request == 255U || keyboardStop;
  if (serialKey && (halt || now - lastKeyTick >= 150U))
  {
    serialKey = 0U;
    waitForRelease = 1U;
  }
  classic_status.KeyboardKey = serialKey;
  classic_status.KeyboardWaitingForRelease = waitForRelease;
  if (halt || serialKey || now - startTick >= RUN_MS)
  {
    classic_status.ActiveID = 0U;
  }
  if (request >= 1U && request <= 4U && !halt && !serialKey &&
      previous == CLASSIC_IDLE && !classic_status.Stopping)
  {
    classic_status.ActiveID = request;
    startTick = now;
    classic_status.SingleTest.Count++;
    classic_status.SingleTest.MotorID = request;
    classic_status.SingleTest.GivenCurrent = 0;
    classic_status.SingleTest.PeakRPM = 0U;
    classic_status.SingleTest.PeakCurrent = 0U;
    classic_status.SingleTest.QueuedFrames = 0U;
  }
  else if (request != 0U && request != 255U)
  {
    classic_status.Rejected++;
  }

  RC_StateTypeDef rc;
  bool rcOnline = RC_Read(&rc);
  classic_status.RemoteOnline = rcOnline;
  ChassisVelocity_TypeDef velocity = {0};
  Classic_ControlSource source = CLASSIC_IDLE;
  /* 正常回中停车保留遥控资格，允许快速跨过中位后继续响应。 */
  if (halt || !rcOnline || serialKey ||
      classic_status.ActiveID || previous == CLASSIC_KEYBOARD || previous == CLASSIC_SINGLE_WHEEL)
  {
    if (classic_status.RemoteArmed)
    {
      classic_status.RemoteDisarms++;
      classic_status.LastDisarm = (!rcOnline ? 1U : 0U) |
          ((online & 0x0FU) != 0x0FU ? 2U : 0U) |
          (elapsed > MAX_AGE_MS ? 4U : 0U) |
          ((keyboardStop || serialKey || previous == CLASSIC_KEYBOARD) ? 8U : 0U) |
          (request == 255U ? 16U : 0U) |
          ((classic_status.ActiveID || previous == CLASSIC_SINGLE_WHEEL) ? 32U : 0U);
    }
    classic_status.RemoteArmed = 0U;
  }
  if (!halt && !classic_status.Stopping)
  {
    if (serialKey)
    {
      source = CLASSIC_KEYBOARD;
      velocity = KeyboardVelocity(serialKey);
    }
    else if (classic_status.ActiveID)
    {
      source = CLASSIC_SINGLE_WHEEL;
    }
    else if (rcOnline && previous != CLASSIC_KEYBOARD && previous != CLASSIC_SINGLE_WHEEL)
    {
      ChassisVelocity_TypeDef remote = RemoteVelocity(&rc);
      if (remote.ForwardMps == 0.0f && remote.LeftMps == 0.0f && remote.YawRadps == 0.0f)
      {
        classic_status.RemoteArmed = 1U;
      }
      else if (classic_status.RemoteArmed)
      {
        source = CLASSIC_REMOTE;
        velocity = remote;
      }
    }
  }
  if (previous != CLASSIC_IDLE && source == CLASSIC_IDLE)
  {
    classic_status.Stopping = 1U;
  }
  classic_status.Source = source;
  classic_status.ForwardMps = velocity.ForwardMps;
  classic_status.LeftMps = velocity.LeftMps;
  classic_status.YawRadps = velocity.YawRadps;

  for (uint8_t i = 0U; i < 4U; i++)
  {
    classic_status.TargetRPM[i] = 0.0f;
    if (source != previous || classic_status.Stopping ||
        source == CLASSIC_IDLE || source == CLASSIC_SINGLE_WHEEL)
    {
      Chassis_SpeedControl_Reset(&speedControllers[i]);
    }
  }
  int16_t current[4] = {0};
  if (classic_status.Stopping)
  {
    /* HAL 自动重发已关闭。三份独立的零给定降低单帧丢失影响。 */
    static uint8_t zeroCount;
    if (stopPending && wheelTx.Pending)
    {
      return;
    }
    if (stopPending)
    {
      stopPending = 0U;
      if (wheelTx.Flags & CAN_TSR_TXOK0)
      {
        zeroCount++;
      }
    }
    if (zeroCount >= 3U)
    {
      zeroCount = 0U;
      classic_status.Stopping = 0U;
    }
    else if (SendGroup(current) == HAL_OK)
    {
      stopPending = 1U;
    }
  }
  else if (source != CLASSIC_IDLE)
  {
    WheelSpeed_TypeDef speeds;
    static const OmniWheel_InitTypeDef geometry = {
      .WheelRadiusM = CLASSIC_WHEEL_RADIUS_M, .CentreDistanceM = CLASSIC_CENTRE_RADIUS_M
    };
    bool group = source != CLASSIC_SINGLE_WHEEL;
    if (group && !OmniWheel_Inverse(&geometry, &velocity, &speeds))
    {
      classic_status.Stopping = 1U;
      serialKey = 0U;
      waitForRelease = 1U;
      for (uint8_t i = 0U; i < 4U; i++)
      {
        Chassis_SpeedControl_Reset(&speedControllers[i]);
      }
      return;
    }
    for (uint8_t i = 0U; i < 4U; i++)
    {
      if (!group && classic_status.ActiveID != i + 1U) continue;
      float given;
      if (group)
      {
        /* 轮缘速度经减速比换算为转子 rpm，每个轮子使用独立 PI 状态。 */
        float mps = wheelDirection[i] * speeds.Radps[i] * CLASSIC_WHEEL_RADIUS_M;
        float targetRPM = mps / metresPerRotorRPM;
        classic_status.TargetRPM[i] = targetRPM;
        given = Chassis_SpeedControl_Update(&speedControllers[i], targetRPM, rpm[i], elapsed * 0.001f);
      }
      else
      {
        /* 固定电流用于记录从静止起转的最小给定，不依赖当前转速。 */
        given = SINGLE_WHEEL_CURRENT;
      }
      float limit = speedControllers[i].Init.CurrentLimit;
      if (given > limit) given = limit;
      if (given < -limit) given = -limit;
      current[i] = (int16_t)given;
    }
    HAL_StatusTypeDef transmitResult = SendGroup(current);
    if (transmitResult != HAL_OK)
    {
      if (transmitResult == HAL_BUSY) return;
      classic_status.ActiveID = 0U;
      classic_status.KeyboardKey = 0U;
      serialKey = 0U;
      waitForRelease = 1U;
      classic_status.Stopping = 1U;
      for (uint8_t i = 0U; i < 4U; i++)
      {
        Chassis_SpeedControl_Reset(&speedControllers[i]);
      }
    }
    else if (group)
    {
      /* 回传最终提交的整数给定，后续功率分配也在此处接入外部抗饱和。 */
      for (uint8_t i = 0U; i < 4U; i++)
      {
        (void)Chassis_SpeedControl_ApplyOutputFeedback(&speedControllers[i], current[i],
                                                     elapsed * 0.001f);
      }
    }
    else
    {
      classic_status.SingleTest.GivenCurrent = current[classic_status.ActiveID - 1U];
      classic_status.SingleTest.QueuedFrames++;
    }
  }
}

/**
  * @brief  在主循环中发送所选轮位的 JustFloat 波形。
  * @note   USART1 TX 由本函数负责，采样间隔为 10 ms。
  */
void Classic_VofaPoll(void)
{
  static uint8_t frame[VOFA_CHANNEL_COUNT * sizeof(float) + 4U];
  static size_t position = sizeof(frame);
  static uint32_t lastSampleTick;
  static uint32_t sampleNumber;

  if (testCAN == NULL)
  {
    return;
  }

  if (position < sizeof(frame))
  {
    if ((USART1->SR & USART_SR_TXE) != 0U)
    {
      USART1->DR = frame[position++];
    }
    return;
  }

  uint32_t now = HAL_GetTick();
  if (now - lastSampleTick < VOFA_SAMPLE_MS)
  {
    return;
  }
  lastSampleTick = now;

  const unsigned index = VOFA_MOTOR_INDEX;
  float channel[VOFA_CHANNEL_COUNT];
  uint32_t mask = __get_PRIMASK();
  __disable_irq();
  channel[0] = (float)now * 0.001f;
  channel[1] = classic_status.TargetRPM[index];
  channel[2] = classic_status.Feedback[index].RotorRPM;
  channel[3] = channel[1] - channel[2];
  channel[4] = speedControllers[index].PID.Proportional;
  channel[5] = speedControllers[index].PID.Integral;
  channel[6] = speedControllers[index].PID.Derivative;
  channel[7] = speedControllers[index].PID.Output;
  channel[8] = classic_status.QueuedCurrent[index];
  channel[9] = classic_status.Feedback[index].CurrentRaw;
  channel[10] = (float)classic_status.Source;
  channel[11] = (float)classic_status.OnlineMask;
  channel[12] = (float)classic_status.Stopping;
  channel[13] = (float)sampleNumber++;
  __set_PRIMASK(mask);

  memcpy(frame, channel, sizeof(channel));
  const uint8_t tail[4] = {0x00U, 0x00U, 0x80U, 0x7FU};
  memcpy(frame + sizeof(channel), tail, sizeof(tail));
  position = 0U;
}
