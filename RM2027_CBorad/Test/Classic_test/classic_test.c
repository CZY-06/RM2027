/**
  * @file    classic_test.c
  * @brief   CAN1 四轮速度闭环与遥控、键盘控制仲裁。
  */
#include "classic_test.h"
#include "3508_Driver.h"
#include "OmniWheel.h"
#include "RC_Control.h"
#include "Chassis_SpeedControl.h"
#include <math.h>

#define CONTROL_MS      10U
#define MAX_AGE_MS      50U
#define RUN_MS         500U
#define TARGET_MPS       0.08f
#define SINGLE_WHEEL_CURRENT 900.0f  /* 保留的单轮诊断给定，正式驾驶使用独立速度 PI。 */

volatile Classic_StatusTypeDef classic_status;
volatile uint8_t classic_request;

static CAN_HandleTypeDef *testCAN;
static M3508_HandleTypeDef wheels[4];
static Chassis_SpeedControl_HandleTypeDef speedControllers[4];
static uint32_t lastPoll;
static uint32_t startTick;
static uint32_t stopMailbox;
static uint32_t trackedMailboxes;
static uint8_t stopPending;

/* ID 顺序：右前、左前、左后、右后。正转对应逆时针切向为 +1。 */
static const int8_t wheelDirection[4] = {1, 1, 1, 1};
static uint8_t serialKey;
static uint32_t lastKeyTick;
static uint8_t waitForRelease;

static uint8_t keyboardStop;

static void PollKeyboard(void)
{
  uint32_t status = USART1->SR;
  if ((status & (USART_SR_RXNE | USART_SR_ORE | USART_SR_FE | USART_SR_NE)) == 0U)
  {
    return;
  }
  uint8_t key = (uint8_t)USART1->DR;
  if (status & (USART_SR_ORE | USART_SR_FE | USART_SR_NE))
  {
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
    case 'q': velocity.YawRadps = 0.32f; break;
    case 'e': velocity.YawRadps = -0.32f; break;
  }
  return velocity;
}

/* 原始中心化值在 ±40 内归零，剩余行程线性映射到 [-1, 1]。 */
static float StickFraction(int16_t raw)
{
  int magnitude = raw < 0 ? -(int)raw : raw;
  if (magnitude <= 40) return 0.0f;
  if (magnitude > 660) magnitude = 660;
  float fraction = (magnitude - 40) / 620.0f;
  return raw < 0 ? -fraction : fraction;
}

static ChassisVelocity_TypeDef RemoteVelocity(const RC_StateTypeDef *rc)
{
  float forward, left, yaw;
  if (rc->Protocol == RC_DT7)
  {
    forward = StickFraction(rc->Input.DT7.LeftY);
    left = -StickFraction(rc->Input.DT7.LeftX);
    yaw = -StickFraction(rc->Input.DT7.RightX);
  }
  else
  {
    /* RF206S 沿用旧队配置：CH3 前推为负。实车调试时确认三轴极性。 */
    forward = -StickFraction(rc->Input.ET08.LeftY);
    left = -StickFraction(rc->Input.ET08.LeftX);
    yaw = -StickFraction(rc->Input.ET08.RightX);
  }
  float norm = sqrtf(forward * forward + left * left);
  if (norm > 1.0f)
  {
    forward /= norm;
    left /= norm;
  }
  return (ChassisVelocity_TypeDef){forward * TARGET_MPS, left * TARGET_MPS, yaw * 0.32f};
}

/**
  * @brief  建立 ID 1 至 4 的底盘实例并监听标准数据帧 0x201 至 0x205。
  * @param  can 已执行 MX_CAN1_Init 的 CAN1 句柄。
  * @retval HAL_OK 初始化完成，其他值表示配置失败。
  */
HAL_StatusTypeDef Classic_TestInit(CAN_HandleTypeDef *can)
{
  if (can == NULL || testCAN != NULL)
  {
    return HAL_ERROR;
  }
  Chassis_SpeedControl_InitTypeDef speedInit;
  Chassis_SpeedControl_StructInit(&speedInit);
  for (uint8_t i = 0; i < 4U; i++)
  {
    M3508_InitTypeDef init = {.CAN = can, .MotorID = i + 1U};
    if (M3508_Init(&wheels[i], &init) != HAL_OK ||
        !Chassis_SpeedControl_Init(&speedControllers[i], &speedInit))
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
  f.SlaveStartFilterBank = 14U;
  f.FilterIdHigh = wheels[0].FeedbackID << 5;
  f.FilterIdLow = wheels[1].FeedbackID << 5;
  f.FilterMaskIdHigh = wheels[2].FeedbackID << 5;
  f.FilterMaskIdLow = wheels[3].FeedbackID << 5;
  if (HAL_CAN_ConfigFilter(can, &f) != HAL_OK)
  {
    return HAL_ERROR;
  }
  f.FilterBank = 1U;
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

/* 当前 CAN1 仅由本测试发送。邮箱复用之前读取完成位，不清除停车流程使用的 TXOK。 */
static void ObserveTxResults(void)
{
  uint32_t tsr = testCAN->Instance->TSR;
  for (unsigned i = 0U; i < 3U; i++)
  {
    uint32_t bit = 1U << i;
    uint32_t flags = tsr >> (8U * i);
    if ((trackedMailboxes & bit) == 0U || (flags & CAN_TSR_RQCP0) == 0U) continue;
    if (flags & CAN_TSR_TXOK0) classic_status.TxOK++;
    if (flags & CAN_TSR_ALST0) classic_status.TxArbitrationLost++;
    if (flags & CAN_TSR_TERR0) classic_status.TxBusError++;
    trackedMailboxes &= ~bit;
  }
}

/** @brief 按电调 ID 顺序写入四轮电流给定。 */
static HAL_StatusTypeDef SendGroup(const int16_t current[4], uint32_t *mailbox)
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
  HAL_StatusTypeDef status = HAL_BUSY;
  if (HAL_CAN_GetTxMailboxesFreeLevel(testCAN) != 0U)
  {
    status = HAL_CAN_AddTxMessage(testCAN, &header, data, mailbox);
  }
  if (status == HAL_OK)
  {
    for (uint8_t i = 0U; i < 4U; i++) classic_status.QueuedCurrent[i] = current[i];
    trackedMailboxes |= *mailbox;
    classic_status.TxQueued++;
  }
  else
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
  if (halt || !rcOnline || serialKey || classic_status.Stopping ||
      classic_status.ActiveID || previous == CLASSIC_KEYBOARD || previous == CLASSIC_SINGLE_WHEEL)
  {
    if (classic_status.RemoteArmed)
    {
      classic_status.RemoteDisarms++;
      classic_status.LastDisarm = (!rcOnline ? 1U : 0U) |
          ((online & 0x0FU) != 0x0FU ? 2U : 0U) |
          (elapsed > MAX_AGE_MS ? 4U : 0U) |
          ((keyboardStop || serialKey || previous == CLASSIC_KEYBOARD) ? 8U : 0U) |
          ((classic_status.Stopping || request == 255U) ? 16U : 0U) |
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

  classic_status.StartingMask = 0U;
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
    if (stopPending && HAL_CAN_IsTxMessagePending(testCAN, stopMailbox))
    {
      return;
    }
    if (stopPending)
    {
      stopPending = 0U;
      if (testCAN->Instance->TSR & (CAN_TSR_TXOK0 << (8U * POSITION_VAL(stopMailbox))))
      {
        zeroCount++;
      }
    }
    if (zeroCount >= 3U)
    {
      zeroCount = 0U;
      classic_status.Stopping = 0U;
    }
    else if (SendGroup(current, &stopMailbox) == HAL_OK)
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
        if (speedControllers[i].Starting) classic_status.StartingMask |= 1U << i;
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
    uint32_t mailbox;
    if (SendGroup(current, &mailbox) != HAL_OK)
    {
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
    else if (!group)
    {
      classic_status.SingleTest.GivenCurrent = current[classic_status.ActiveID - 1U];
      classic_status.SingleTest.QueuedFrames++;
    }
  }
}
