/**
  * @file    Remote_Control_test.c
  * @brief   统一接收超时、摇杆方向、死区和 ET08 拨杆档位。
  */
#include "Remote_Control_test.h"

#define REMOTE_STICK_DEADBAND   60        /*!< 摇杆相对中位的死区阈值（通道计数），幅值小于或等于此值时输出零。 */
#define REMOTE_STICK_FULL      660        /*!< 满杆对应的通道计数幅值，归一化前按此值限幅。 */

static RemoteControlTest_InputTypeDef snapshot = {.SA = ET08_SWITCH_UNKNOWN, .SB = ET08_SWITCH_UNKNOWN,
    .SC = ET08_SWITCH_UNKNOWN, .SD = ET08_SWITCH_UNKNOWN};

/* 与实车标定一致，死区外按剩余行程线性映射。 */
static float StickFraction(int raw)
{
  int magnitude = raw < 0 ? -raw : raw;
  if (magnitude <= REMOTE_STICK_DEADBAND) return 0.0f;
  if (magnitude > REMOTE_STICK_FULL) magnitude = REMOTE_STICK_FULL;
  float fraction = (float)(magnitude - REMOTE_STICK_DEADBAND) /
                   (REMOTE_STICK_FULL - REMOTE_STICK_DEADBAND);
  return raw < 0 ? -fraction : fraction;
}

/**
  * @brief  启动遥控器 DMA 接收，沿用实车的 200 ms 超时。
  * @param  uart 已初始化的接收串口。
  * @param  protocol 本次使用的 ET08 或 DT7 协议。
  * @retval 接收层的 HAL 初始化结果。
  */
HAL_StatusTypeDef RemoteControlTest_Init(UART_HandleTypeDef *uart, RC_Protocol protocol)
{
  RC_InitTypeDef config;
  RC_StructInit(&config);
  config.UART = uart;
  config.Protocol = protocol;
  config.TimeoutMs = 200U;
  return RC_Init(&config);
}

/**
  * @brief  从同一份接收快照生成归一化输入。离线时轴值归零，档位为未知。
  * @param  input 本次输出，保留接收层的诊断计数。
  * @retval true 表示遥控在线且输入有效。
  */
static bool UpdateInput(RemoteControlTest_InputTypeDef *input)
{
  if (input == NULL) return false;
  *input = (RemoteControlTest_InputTypeDef){.SA = ET08_SWITCH_UNKNOWN, .SB = ET08_SWITCH_UNKNOWN,
    .SC = ET08_SWITCH_UNKNOWN, .SD = ET08_SWITCH_UNKNOWN};
  if (!RC_Read(&input->Receiver)) return false;
  if (input->Receiver.Protocol == RC_ET08)
  {
    const ET08_StateTypeDef *rc = &input->Receiver.Input.ET08;
    input->Forward = StickFraction(rc->LeftY);
    input->Left = StickFraction(rc->LeftX);
    input->Turn = StickFraction(rc->RightX);
    input->Pitch = StickFraction(rc->RightY);
    if (rc->SaSb <= 5U)
    {
      input->SA = rc->SaSb < 3U ? 0U : 2U;
      input->SB = rc->SaSb % 3U;
    }
    if (rc->SdSc <= 5U)
    {
      input->SD = rc->SdSc < 3U ? 0U : 2U;
      input->SC = rc->SdSc % 3U;
    }
  }
  else
  {
    const DT7_StateTypeDef *rc = &input->Receiver.Input.DT7;
    input->Forward = StickFraction(rc->LeftY);
    input->Left = -StickFraction(rc->LeftX);
    input->Turn = -StickFraction(rc->RightX);
    input->Pitch = StickFraction(rc->RightY);
  }
  return true;
}

/** @brief 每轮更新一次接收、超时和操纵输入，三个执行模块共享本轮结果。 */
void RemoteControlTest_Poll(void)
{
  RC_Poll();
  snapshot.Receiver.Online = UpdateInput(&snapshot);
}

/** @brief 复制本轮的遥控输入快照。 */
bool RemoteControlTest_Read(RemoteControlTest_InputTypeDef *input)
{
  if (input == NULL) return false;
  *input = snapshot;
  return input->Receiver.Online;
}
