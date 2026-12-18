/** @file test_fold_telemetry.c
  * @brief 从下板 CAN1 轮询入口验证颈部遥测、独立过期及心跳隔离。
  */
#include "Two_Board.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

CAN_TypeDef test_can1;
static CAN_HandleTypeDef can = {.Instance = CAN1};
static uint32_t now;
static CAN_RxHeaderTypeDef frame;
static uint8_t payload[8];
static bool queued;

uint32_t HAL_GetTick(void) { return now; }
HAL_StatusTypeDef HAL_CAN_Start(CAN_HandleTypeDef *bus) { assert(bus == &can); return HAL_OK; }
HAL_StatusTypeDef HAL_CAN_ConfigFilter(CAN_HandleTypeDef *bus, CAN_FilterTypeDef *f)
{
  assert(bus == &can && f->FilterFIFOAssignment == CAN_FILTER_FIFO1);
  assert(f->FilterIdHigh == (0x101U << 5) && f->FilterMaskIdHigh == (0x113U << 5));
  assert(f->FilterIdLow == (0x102U << 5));
  assert(f->FilterMaskIdLow == (0x114U << 5));
  return HAL_OK;
}
uint32_t HAL_CAN_GetRxFifoFillLevel(CAN_HandleTypeDef *bus, uint32_t fifo)
{
  assert(bus == &can && fifo == CAN_RX_FIFO1);
  return queued;
}
HAL_StatusTypeDef HAL_CAN_GetRxMessage(CAN_HandleTypeDef *bus, uint32_t fifo,
                                      CAN_RxHeaderTypeDef *header, uint8_t *data)
{
  assert(bus == &can && fifo == CAN_RX_FIFO1 && queued);
  *header = frame;
  memcpy(data, payload, sizeof(payload));
  queued = false;
  return HAL_OK;
}
uint32_t HAL_CAN_GetTxMailboxesFreeLevel(CAN_HandleTypeDef *bus) { assert(bus == &can); return 0U; }
HAL_StatusTypeDef HAL_CAN_AddTxMessage(CAN_HandleTypeDef *bus, const CAN_TxHeaderTypeDef *header,
                                      const uint8_t *data, uint32_t *mailbox)
{
  (void)bus; (void)header; (void)data; (void)mailbox;
  return HAL_ERROR;
}
static void Receive(TwoBoard_HandleTypeDef *link, uint32_t id, const uint8_t data[8])
{
  frame = (CAN_RxHeaderTypeDef){.IDE=CAN_ID_STD,.RTR=CAN_RTR_DATA,.DLC=8U,.StdId=id};
  memcpy(payload, data, sizeof(payload));
  queued = true;
  TwoBoard_Poll(link);
}
int main(void)
{
  TwoBoard_InitTypeDef config;
  TwoBoard_StructInit(&config);
  config.CAN = &can;
  TwoBoard_HandleTypeDef link;
  TwoBoard_FoldTelemetryTypeDef fold;
  assert(TwoBoard_Init(&link, &config) == HAL_OK);
  Receive(&link, 0x114U, (uint8_t[8]){0x34,0x12,1,0,7,8,0,0x80});
  TwoBoard_ReadFoldTelemetry(&link, &fold);
  assert(!fold.StatusValid && fold.DiagnosticValid && fold.Fault == 0x80U);
  Receive(&link, 0x113U, (uint8_t[8]){4,0x6f,0x16,0xfc,0x08,0xf8,0x64,0x00});
  TwoBoard_ReadFoldTelemetry(&link, &fold);
  assert(fold.StatusValid && fold.Phase == 4U && fold.Flags == 0x6fU);
  assert(fabsf(fold.MeasuredRad + 1.002f) < 0.0001f && fabsf(fold.TargetRad + 2.040f) < 0.0001f);
  assert(!TwoBoard_Online(&link));
  TwoBoard_FrictionTelemetryTypeDef friction;
  Receive(&link, 0x102U, (uint8_t[8]){0x60,0xf0,0xa0,0x0f,0x9c,0xff,0x64,0});
  assert(TwoBoard_ReadFrictionTelemetry(&link, &friction));
  assert(friction.RightRPM == -4000 && friction.LeftRPM == 4000);
  assert(friction.RightCurrent == -100 && friction.LeftCurrent == 100);
  assert(!TwoBoard_Online(&link));
  now = 200U;
  TwoBoard_ReadFoldTelemetry(&link, &fold);
  assert(!fold.StatusValid && fold.DiagnosticValid && fold.BusReceived == 0x1234U);
  now = 300U;
  assert(!TwoBoard_ReadFrictionTelemetry(&link, &friction) && !friction.Valid);
  now = 600U;
  TwoBoard_ReadFoldTelemetry(&link, &fold);
  assert(!fold.DiagnosticValid);
  Receive(&link, 0x101U, (uint8_t[8]){2,0,0,0,0,0,0,0});
  assert(TwoBoard_Online(&link));
  puts("Fold telemetry: decode, independent expiry and heartbeat isolation PASS");
  return 0;
}
