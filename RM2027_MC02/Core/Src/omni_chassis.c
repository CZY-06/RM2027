/**
  * @file    omni_chassis.c
  * @brief   车体逆运动学、转子速度 PI 与四台 C620 的组帧控制。
  */
#include "omni_chassis.h"
#include <math.h>
#include <string.h>

#define CONTROL_PERIOD_MS       5U
#define FEEDBACK_TIMEOUT_MS    50U
#define COMMAND_TIMEOUT_MS    100U

typedef struct
{
  int16_t RPM;
  uint32_t Tick;
  uint8_t Received;
} WheelFeedback;

static OmniChassis_InitTypeDef setup;
static M3508_HandleTypeDef wheels[OMNI_WHEEL_COUNT];
static FDCAN_HandleTypeDef *bus;
static float target[OMNI_WHEEL_COUNT];
static float integral[OMNI_WHEEL_COUNT];
static uint32_t lastCommand;
static uint32_t lastUpdate;
static uint8_t commanded;

static volatile WheelFeedback feedback[OMNI_WHEEL_COUNT];

/**
  * @brief  提供示例电调编号；机械参数和 PI 由调用者按实车填写。
  * @param  config 接收配置的结构体。
  * @retval None
  */
void OmniChassis_StructInit(OmniChassis_InitTypeDef *config)
{
  if (config != NULL)
  {
    *config = (OmniChassis_InitTypeDef){.MotorID = {1, 2, 3, 4},
                                        .Direction = {1, 1, 1, 1}};
  }
}

static uint8_t PositiveFinite(float value)
{
  return isfinite(value) && value > 0.0f;
}

/**
  * @brief  初始化四轮实例，独占本总线 FIFO0 并启动 CAN；应在 MX_FDCANx_Init 后调用一次。
  * @param  can 已配置为经典 CAN 的句柄。
  * @param  config 实车参数，轮序由 OmniWheel 指定。
  * @retval HAL_OK 配置成功，其他值表示参数、资源或 HAL 操作失败。
  */
HAL_StatusTypeDef OmniChassis_Init(FDCAN_HandleTypeDef *can, const OmniChassis_InitTypeDef *config)
{
  if (bus != NULL || can == NULL || config == NULL ||
      !PositiveFinite(config->WheelRadiusM) || !PositiveFinite(config->CentreDistanceM) ||
      !PositiveFinite(config->Reduction) || !PositiveFinite(config->MaxRotorRPM) ||
      !PositiveFinite(config->Kp) || !isfinite(config->Ki) || config->Ki < 0.0f ||
      config->CurrentLimit <= 0 || config->CurrentLimit > 16384 ||
      can->Init.StdFiltersNbr < 1U || can->Init.RxFifo0ElmtsNbr == 0U ||
      can->Init.TxFifoQueueElmtsNbr == 0U)
  {
    return HAL_ERROR;
  }

  uint32_t used = 0U;
  for (unsigned i = 0U; i < OMNI_WHEEL_COUNT; ++i)
  {
    M3508_InitTypeDef motor = {.CAN = can, .MotorID = config->MotorID[i]};
    if (M3508_Init(&wheels[i], &motor) != HAL_OK ||
        wheels[i].CommandID != wheels[0].CommandID ||
        (used & (1U << motor.MotorID)) != 0U ||
        (config->Direction[i] != 1 && config->Direction[i] != -1))
    {
      return HAL_ERROR;
    }
    used |= 1U << motor.MotorID;
  }

  FDCAN_FilterTypeDef filter = {0};
  filter.IdType = FDCAN_STANDARD_ID;
  filter.FilterType = FDCAN_FILTER_RANGE;
  filter.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
  filter.FilterID1 = (wheels[0].MotorID <= 4U) ? 0x201U : 0x205U;
  filter.FilterID2 = filter.FilterID1 + 3U;
  if (HAL_FDCAN_ConfigFilter(can, &filter) != HAL_OK ||
      HAL_FDCAN_ConfigGlobalFilter(can, FDCAN_REJECT, FDCAN_REJECT,
                                  FDCAN_REJECT_REMOTE, FDCAN_REJECT_REMOTE) != HAL_OK ||
      HAL_FDCAN_ActivateNotification(can, FDCAN_IT_RX_FIFO0_NEW_MESSAGE, 0U) != HAL_OK)
  {
    return HAL_ERROR;
  }
  setup = *config;
  bus = can;
  if (HAL_FDCAN_Start(can) != HAL_OK)
  {
    bus = NULL;
    return HAL_ERROR;
  }
  lastUpdate = HAL_GetTick();
  return HAL_OK;
}

/**
  * @brief  将车体速度投影到轮子切向，统一换算为转子 rpm，超限时四轮同比缩放。
  * @param  forwardMps 前进速度 m/s。
  * @param  leftMps 左移速度 m/s。
  * @param  yawRadps 逆时针角速度 rad/s。
  * @retval HAL_OK 已刷新指令；HAL_ERROR 未初始化或输入无效。
  */
HAL_StatusTypeDef OmniChassis_SetVelocity(float forwardMps, float leftMps, float yawRadps)
{
  if (bus == NULL || !isfinite(forwardMps) || !isfinite(leftMps) || !isfinite(yawRadps))
  {
    OmniChassis_Stop();
    return HAL_ERROR;
  }
  const float diagonal = 0.70710678f;
  const float rotation = yawRadps * setup.CentreDistanceM;
  const float rpmPerMps = 9.54929659f * setup.Reduction / setup.WheelRadiusM;
  float speed[OMNI_WHEEL_COUNT] = {
    diagonal * (-forwardMps + leftMps) + rotation,
    diagonal * ( forwardMps + leftMps) + rotation,
    diagonal * (-forwardMps - leftMps) + rotation,
    diagonal * ( forwardMps - leftMps) + rotation
  };
  float peak = setup.MaxRotorRPM;
  for (unsigned i = 0U; i < OMNI_WHEEL_COUNT; ++i)
  {
    speed[i] *= rpmPerMps * setup.Direction[i];
    if (!isfinite(speed[i]))
    {
      OmniChassis_Stop();
      return HAL_ERROR;
    }
    peak = fmaxf(peak, fabsf(speed[i]));
  }
  for (unsigned i = 0U; i < OMNI_WHEEL_COUNT; ++i)
  {
    target[i] = speed[i] * (setup.MaxRotorRPM / peak);
  }
  lastCommand = HAL_GetTick();
  commanded = 1U;
  return HAL_OK;
}

/** @brief 撤销速度命令，下个控制周期发送零电流。 */
void OmniChassis_Stop(void)
{
  commanded = 0U;
  memset(integral, 0, sizeof(integral));
}

/** @brief FIFO0 中断中记录四轮转子 rpm；每帧按电调反馈 ID 分发。 */
void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *can, uint32_t flags)
{
  if (can != bus || (flags & FDCAN_IT_RX_FIFO0_NEW_MESSAGE) == 0U)
  {
    return;
  }
  while (HAL_FDCAN_GetRxFifoFillLevel(can, FDCAN_RX_FIFO0) != 0U)
  {
    FDCAN_RxHeaderTypeDef header;
    uint8_t data[8];
    if (HAL_FDCAN_GetRxMessage(can, FDCAN_RX_FIFO0, &header, data) != HAL_OK)
    {
      break;
    }
    if (header.IdType != FDCAN_STANDARD_ID || header.RxFrameType != FDCAN_DATA_FRAME ||
        header.FDFormat != FDCAN_CLASSIC_CAN || header.DataLength != FDCAN_DLC_BYTES_8)
    {
      continue;
    }
    for (unsigned i = 0U; i < OMNI_WHEEL_COUNT; ++i)
    {
      if (header.Identifier == wheels[i].FeedbackID)
      {
        feedback[i].RPM = (int16_t)(((uint16_t)data[2] << 8) | data[3]);
        feedback[i].Tick = HAL_GetTick();
        feedback[i].Received = 1U;
        break;
      }
    }
  }
}

/** @brief 四轮速度 PI，限幅方向与误差同向时暂停积分。 */
static int16_t WheelCurrent(unsigned i, int16_t measured, float dt, float *nextIntegral)
{
  float error = target[i] - measured;
  float limit = setup.CurrentLimit;
  float candidate = fminf(limit, fmaxf(-limit, integral[i] + error * setup.Ki * dt));
  float proportional = setup.Kp * error;
  float output = proportional + candidate;
  if ((output > limit && error > 0.0f) || (output < -limit && error < 0.0f))
  {
    candidate = integral[i];
  }
  *nextIntegral = candidate;
  return (int16_t)fminf(limit, fmaxf(-limit, proportional + candidate));
}

/**
  * @brief  在主循环连续调用；满 5 ms 执行一次。反馈或指令过期时整组输出零电流。
  * @retval HAL_OK 无需更新或已入队，HAL_BUSY FIFO 满，HAL_ERROR 总线不可用。
  */
HAL_StatusTypeDef OmniChassis_Update(void)
{
  if (bus == NULL)
  {
    return HAL_ERROR;
  }
  uint32_t now = HAL_GetTick();
  uint32_t elapsed = now - lastUpdate;
  if (elapsed < CONTROL_PERIOD_MS)
  {
    return HAL_OK;
  }

  WheelFeedback sample[OMNI_WHEEL_COUNT];
  uint32_t mask = __get_PRIMASK();
  __disable_irq();
  now = HAL_GetTick();
  for (unsigned i = 0U; i < OMNI_WHEEL_COUNT; ++i)
  {
    sample[i] = feedback[i];
  }
  __set_PRIMASK(mask);

  elapsed = now - lastUpdate;
  lastUpdate = now;
  uint8_t active = commanded && now - lastCommand <= COMMAND_TIMEOUT_MS &&
                   elapsed <= FEEDBACK_TIMEOUT_MS;
  for (unsigned i = 0U; i < OMNI_WHEEL_COUNT; ++i)
  {
    if (!sample[i].Received || now - sample[i].Tick > FEEDBACK_TIMEOUT_MS)
    {
      active = 0U;
    }
  }
  if (!active)
  {
    OmniChassis_Stop();
  }
  if (HAL_FDCAN_GetTxFifoFreeLevel(bus) == 0U)
  {
    return HAL_BUSY;
  }

  float nextIntegral[OMNI_WHEEL_COUNT] = {0};
  uint8_t data[8] = {0};
  for (unsigned i = 0U; i < OMNI_WHEEL_COUNT; ++i)
  {
    if (active)
    {
      uint16_t current = (uint16_t)WheelCurrent(i, sample[i].RPM, elapsed * 0.001f,
                                                &nextIntegral[i]);
      uint8_t offset = wheels[i].CommandOffset;
      data[offset] = (uint8_t)(current >> 8);
      data[offset + 1U] = (uint8_t)current;
    }
  }
  FDCAN_TxHeaderTypeDef header = {0};
  header.Identifier = wheels[0].CommandID;
  header.IdType = FDCAN_STANDARD_ID;
  header.TxFrameType = FDCAN_DATA_FRAME;
  header.DataLength = FDCAN_DLC_BYTES_8;
  header.FDFormat = FDCAN_CLASSIC_CAN;
  header.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
  HAL_StatusTypeDef status = HAL_FDCAN_AddMessageToTxFifoQ(bus, &header, data);
  if (status == HAL_OK)
  {
    memcpy(integral, nextIntegral, sizeof(integral));
  }
  return status;
}
