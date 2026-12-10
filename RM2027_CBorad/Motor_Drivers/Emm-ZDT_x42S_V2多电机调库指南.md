# Emm5.0 固件 ZDT_X42S V2 多电机调库指南

板卡版本 V2.0，电机菜单选择 CAN、与主控相同的波特率和固定校验 0x6B。两台电机分别设置地址 1、2。速度命令单位为 **RPM**；位置命令单位为 **脉冲，取决于步距角和细分**。初始化仅绑定地址。速度、位置、同步、停止以及读数接口见 [Emm-ZDT_x42S_V2_Driver.h](Emm-ZDT_x42S_V2_Driver.h)。

## RoboMaster C 型板 接收配置

使用 CAN1 的过滤器 bank 1（bank 0 可留给标准帧电机），32 位列表精确匹配地址 1、2 的扩展数据帧。CAN2 过滤器从 bank 14 开始，多个模块须使用相同分界值。过滤器统一配置后，只启动一次 CAN1。

```c
#include "Emm-ZDT_x42S_V2_Driver.h"
#include "can.h"

static ZDT_Emm_HandleTypeDef motors[2];

static HAL_StatusTypeDef InitStepperMotors(void)
{
  ZDT_Emm_InitTypeDef ZDT_Emm_InitStructure;
  ZDT_Emm_StructInit(&ZDT_Emm_InitStructure);
  ZDT_Emm_InitStructure.CAN = &hcan1;
  for (uint8_t i = 0U; i < 2U; i++)
  {
    ZDT_Emm_InitStructure.Address = i + 1U;
    if (ZDT_Emm_Init(&motors[i], &ZDT_Emm_InitStructure) != HAL_OK)
    {
      return HAL_ERROR;
    }
  }
  CAN_FilterTypeDef filter = {0};
  filter.FilterBank = 1U;
  filter.SlaveStartFilterBank = 14U;
  filter.FilterMode = CAN_FILTERMODE_IDLIST;
  filter.FilterScale = CAN_FILTERSCALE_32BIT;
  filter.FilterFIFOAssignment = CAN_FILTER_FIFO0;
  filter.FilterActivation = ENABLE;
  uint32_t first = (0x100U << 3) | CAN_ID_EXT;
  uint32_t second = (0x200U << 3) | CAN_ID_EXT;
  filter.FilterIdHigh = first >> 16;
  filter.FilterIdLow = first & 0xFFFFU;
  filter.FilterMaskIdHigh = second >> 16;
  filter.FilterMaskIdLow = second & 0xFFFFU;
  return HAL_CAN_ConfigFilter(&hcan1, &filter);
}
```

## 先读位置

执行 MX_CAN1_Init、InitStepperMotors，调用 HAL_CAN_Start 和 HAL_CAN_ActivateNotification（CAN_IT_RX_FIFO0_MSG_PENDING） 后，调用 `ZDT_Emm_ReadPosition(&motors[0])`。地址 1 对应扩展 ID 0x100，发送数据为 `36 6B`。在应用统一 FIFO0 分发处用 `ZDT_Emm_DecodeReply(&motors[i], can, &header, data, &reply)` 匹配实例。reply.Code 为 0x36 且数据帧为 7 字节时读取 PositionDeg，0x35 且为 5 字节时读取 SpeedRPM。3 字节回复读取 Status，0x02 表示接受，0x9F 表示动作完成，0xE2/0xEE 表示错误。解析成功只说明帧格式正确。

## 运动调用

发送 `ZDT_Emm_Enable(&motors[0], 1U, 0U)` 后等待设备应答。低速示例为 `ZDT_Emm_SetSpeed(&motors[0], 0U, 10U, 10U, 0U)`，目标 10 RPM。停止用 `ZDT_Emm_Stop(&motors[0], 0U)`。同步位置控制时，分别给两个实例调用 SetPosition，最后一个参数置 1；确认各自缓存成功后用 `ZDT_Emm_TriggerSync(&hcan1)` 广播触发。广播作用于总线上所有已缓存同步命令的设备。

HAL_OK 表示整条命令已进入主控发送邮箱。HAL_BUSY 表示可用槽位不足，本次未入队。若硬件报错中断多包发送，检查总线和设备应答后再决定是否重新发送。不要盲目重复相对运动。最长命令占用 2 个发送邮箱。本例由同一任务发送 ZDT 命令，多包命令按包序号递增提交。手册参考 §4.2、§5.3、§5.5.11 和 §5.5.13。
