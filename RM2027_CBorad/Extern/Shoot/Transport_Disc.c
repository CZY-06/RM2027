/**
  * @file    Transport_Disc.c
  * @brief   ET08 的 SC 中档、左杆前推时运行运输拨盘，按转子反馈闭环。
  */
#include "Board_Config.h"
#if RM2027_BOARD_ROLE == RM2027_ROLE_LOWER
#include "Shoot/Transport_Disc.h"
#include "2006_Driver.h"
#include "PID.h"
#include "Remote_Control_test.h"
#include "Common/CAN_Tx.h"
#include "Remote_Control/OperatingMode.h"

#define DISC_ROTOR_RPM       190.0f  /* 试转目标，按 19:1 换算为输出轴 10 rpm。 */
#define DISC_CURRENT_LIMIT   800.0f  /* C610 原始给定，800 对应 0.8 A。 */
#define DISC_PERIOD_MS        10U         /*!< 拨盘速度控制的更新周期，同时限制停机帧的发送频率（ms）。 */
#define DISC_FEEDBACK_MS      50U         /*!< 拨盘转速反馈和控制更新的有效时限（ms）。 */

static M2006_HandleTypeDef disc;
static PID_HandleTypeDef speedPI;
static TestCAN_TxTypeDef transmission;
static volatile uint32_t feedbackTick;
static volatile int16_t rotorRPM;
static volatile bool received;
static uint32_t lastPoll;
static bool armed;
static bool awaitingSubmit;
static int16_t requestedCurrent;
static int16_t queuedCurrent;

/**
  * @brief  绑定 C610 ID 5 并监听该电调的反馈。
  * @param  can 底盘 C 板的 CAN2。
  * @retval HAL_OK 初始化完成，其他值表示失败。
  */
HAL_StatusTypeDef Disc_TestInit(CAN_HandleTypeDef *can)
{
  M2006_InitTypeDef config = {.CAN = can, .MotorID = 5U};
  PID_InitTypeDef pi;
  PID_StructInit(&pi);
  pi.Kp = 2.0f;
  pi.Ki = 4.0f;
  pi.Kd = 0.0f;
  pi.OutputLimit = DISC_CURRENT_LIMIT;
  pi.IntegralLimit = DISC_CURRENT_LIMIT;
  if (disc.CAN != NULL || !PID_Init(&speedPI, &pi) || M2006_Init(&disc, &config) != HAL_OK)
  {
    return HAL_ERROR;
  }

  CAN_FilterTypeDef filter = {0};
  filter.FilterBank = 15U;
  filter.SlaveStartFilterBank = 14U;
  filter.FilterMode = CAN_FILTERMODE_IDLIST;
  filter.FilterScale = CAN_FILTERSCALE_16BIT;
  filter.FilterFIFOAssignment = CAN_FILTER_FIFO0;
  filter.FilterActivation = ENABLE;
  filter.FilterIdHigh = filter.FilterIdLow = disc.FeedbackID << 5;
  filter.FilterMaskIdHigh = filter.FilterMaskIdLow = disc.FeedbackID << 5;
  if (HAL_CAN_ConfigFilter(can, &filter) != HAL_OK)
  {
    disc.CAN = NULL;
    return HAL_ERROR;
  }
  lastPoll = HAL_GetTick();
  return HAL_OK;
}

/** @brief 保存 C610 ID 5 的转子反馈。 */
void Disc_ParseFeedback(const CAN_RxHeaderTypeDef *header, const uint8_t data[8])
{
  if (header->StdId == disc.FeedbackID)
  {
    rotorRPM = (int16_t)(((uint16_t)data[2] << 8) | data[3]);
    feedbackTick = HAL_GetTick();
    received = true;
  }
}

/** @brief 主循环调用，左杆回中取得资格，前推运行，撤杆发送零电流。 */
void Disc_TestPoll(void)
{
  if (disc.CAN == NULL) return;
  TestCAN_TxPoll();
  uint32_t irqMask = __get_PRIMASK();
  __disable_irq();
  uint32_t now = HAL_GetTick();
  bool fresh = received && now - feedbackTick <= DISC_FEEDBACK_MS;
  int16_t rpm = rotorRPM;
  __set_PRIMASK(irqMask);
  uint32_t elapsed = now - lastPoll;
  if (!LowerMode_Allows(LOWER_DISC) || LowerControl_Read()->Source != CONTROL_RADIO)
  {
    armed = false;
    if (awaitingSubmit && requestedCurrent != 0) requestedCurrent = 0;
    if (transmission.Pending && queuedCurrent != 0) TestCAN_Abort(&transmission);
  }
  if (elapsed >= DISC_PERIOD_MS)
  {
    lastPoll = now;
    RemoteControlTest_InputTypeDef input;
    bool selected = RemoteControlTest_Read(&input) && input.SC == 1U;
    if (!selected || !fresh || LowerControl_Read()->Source != CONTROL_RADIO || !LowerMode_Allows(LOWER_DISC) || elapsed > DISC_FEEDBACK_MS)
    {
      armed = false;
    }
    else if (input.Forward == 0.0f)
    {
      armed = true;
    }

    requestedCurrent = 0;
    if (armed && input.Forward > 0.0f)
    {
      requestedCurrent = (int16_t)PID_Calculate(&speedPI, DISC_ROTOR_RPM, rpm, elapsed * 0.001f);
    }
    else
    {
      PID_Reset(&speedPI);
      if (transmission.Pending && queuedCurrent != 0) TestCAN_Abort(&transmission);
    }
    awaitingSubmit = true;
  }
  if (!awaitingSubmit) return;

  /* 独立测试总线上的 C610 使用 ID 5 槽位，其他槽位填零。 */
  CAN_TxHeaderTypeDef header = {.StdId = disc.CommandID, .IDE = CAN_ID_STD,
      .RTR = CAN_RTR_DATA, .DLC = 8U};
  uint8_t data[8] = {0};
  data[disc.CommandOffset] = (uint8_t)((uint16_t)requestedCurrent >> 8);
  data[disc.CommandOffset + 1U] = (uint8_t)requestedCurrent;
  HAL_StatusTypeDef status = TestCAN_Send(disc.CAN, &header, data, &transmission);
  if (status == HAL_OK)
  {
    queuedCurrent = requestedCurrent;
    awaitingSubmit = false;
  }
  else if (status != HAL_BUSY)
  {
    armed = false;
    PID_Reset(&speedPI);
    requestedCurrent = 0;
  }
}
/** @brief 撤销旧的连续转动请求，向 C610 提交零电流。 */
void Disc_Stop(void)
{
  if (disc.CAN == NULL) return;
  armed = false;
  awaitingSubmit = false;
  requestedCurrent = 0;
  PID_Reset(&speedPI);
  TestCAN_TxPoll();
  if (transmission.Pending && queuedCurrent != 0) TestCAN_Abort(&transmission);
  static uint32_t lastStopTick;
  uint32_t now = HAL_GetTick();
  if (now - lastStopTick < DISC_PERIOD_MS) return;
  CAN_TxHeaderTypeDef header = {
    .StdId = disc.CommandID, .IDE = CAN_ID_STD, .RTR = CAN_RTR_DATA, .DLC = 8U
  };
  const uint8_t data[8] = {0};
  if (TestCAN_Send(disc.CAN, &header, data, &transmission) == HAL_OK)
  {
    queuedCurrent = 0;
    lastStopTick = now;
  }
}

#endif
