#include "RC_Control.h"
#include <string.h>

static RC_InitTypeDef settings;
static RC_StateTypeDef latest;
static volatile bool restart;
static uint8_t buffer[2U * ET08_FRAME_BYTES + 1U];

static void Offline(void)
{
  latest.Online = false;
  memset(&latest.Input, 0, sizeof(latest.Input));
}

static HAL_StatusTypeDef Arm(void)
{
  HAL_StatusTypeDef status = HAL_UARTEx_ReceiveToIdle_DMA(settings.UART, buffer, sizeof(buffer));
  if (status == HAL_OK) __HAL_DMA_DISABLE_IT(settings.UART->hdmarx, DMA_IT_HT);
  return status;
}

/** @brief 默认 DT7、120 ms 超时。调用者补填 UART 句柄。 */
void RC_StructInit(RC_InitTypeDef *config)
{
  if (config != NULL) *config = (RC_InitTypeDef){.Protocol = RC_DT7, .TimeoutMs = 120U};
}

/** @brief 在 MX_DMA_Init 和 MX_USART3_UART_Init 后调用一次。 */
HAL_StatusTypeDef RC_Init(const RC_InitTypeDef *config)
{
  if (settings.UART != NULL || config == NULL || config->UART == NULL ||
      config->UART->hdmarx == NULL || config->TimeoutMs == 0U ||
      (config->Protocol != RC_DT7 && config->Protocol != RC_ET08)) return HAL_ERROR;

  UART_HandleTypeDef *uart = config->UART;
  uart->Init.BaudRate = 100000U;
  uart->Init.WordLength = UART_WORDLENGTH_9B;
  uart->Init.StopBits = config->Protocol == RC_DT7 ? UART_STOPBITS_1 : UART_STOPBITS_2;
  uart->Init.Parity = UART_PARITY_EVEN;
  uart->Init.Mode = UART_MODE_RX;
  if (HAL_UART_Init(uart) != HAL_OK) return HAL_ERROR;
  settings = *config;
  latest.Protocol = config->Protocol;
  HAL_StatusTypeDef status = Arm();
  if (status != HAL_OK) settings.UART = NULL;
  return status;
}

static void Publish(const uint8_t *frame, unsigned length)
{
  if (settings.Protocol == RC_DT7)
  {
    if (!DT7_Decode(frame, length, &latest.Input.DT7))
    {
      latest.BadFrames++;
      return;
    }
  }
  else
  {
    ET08_StateTypeDef decoded;
    if (!ET08_Decode(frame, length, &decoded))
    {
      latest.BadFrames++;
      return;
    }
    if (decoded.Failsafe)
    {
      latest.Failsafe = true;
      Offline();
      return;
    }
    if (decoded.FrameLost)
    {
      latest.LostFrames++;
      return;
    }
    latest.Input.ET08 = decoded;
  }
  latest.Failsafe = false;
  latest.Online = true;
  latest.LastGoodTick = HAL_GetTick();
  latest.GoodFrames++;
}

/** @brief IDLE 提供帧间边界。丢弃不完整批次，下一次空闲后重新对齐。 */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *uart, uint16_t size)
{
  if (uart != settings.UART || HAL_UARTEx_GetRxEventType(uart) == HAL_UART_RXEVENT_HT) return;
  unsigned length = settings.Protocol == RC_DT7 ? DT7_FRAME_BYTES : ET08_FRAME_BYTES;
  if (size == 0U || size > sizeof(buffer) || size % length != 0U)
  {
    latest.BadFrames++;
  }
  else
  {
    for (unsigned pos = 0U; pos < size; pos += length) Publish(buffer + pos, length);
  }
  restart = Arm() != HAL_OK;
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *uart)
{
  if (uart != settings.UART) return;
  latest.UartErrors++;
  Offline();
  restart = true;
}

/** @brief 在主循环调用，恢复异常接收并清除过期输入。 */
void RC_Poll(void)
{
  if (settings.UART == NULL) return;
  uint32_t mask = __get_PRIMASK();
  __disable_irq();
  if (latest.Online && HAL_GetTick() - latest.LastGoodTick >= settings.TimeoutMs) Offline();
  if (restart && settings.UART->RxState == HAL_UART_STATE_READY &&
      settings.UART->hdmarx->State == HAL_DMA_STATE_READY)
  {
    restart = Arm() != HAL_OK;
  }
  __set_PRIMASK(mask);
}

/** @brief 复制一致快照。离线时清零输入，但保留统计供调试。 */
bool RC_Read(RC_StateTypeDef *state)
{
  if (state == NULL || settings.UART == NULL) return false;
  uint32_t mask = __get_PRIMASK();
  __disable_irq();
  *state = latest;
  uint32_t now = HAL_GetTick();
  __set_PRIMASK(mask);
  if (now - state->LastGoodTick >= settings.TimeoutMs)
  {
    state->Online = false;
    memset(&state->Input, 0, sizeof(state->Input));
  }
  return state->Online;
}
