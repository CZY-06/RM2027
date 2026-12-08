# Emm5.0 固件 ZDT_X42S V2 多电机调库指南

板卡版本 V2.0，电机菜单选择 CAN、与主控相同的波特率和固定校验 0x6B。两台电机分别设置地址 1、2。速度命令单位为 **RPM**；位置命令单位为 **脉冲，取决于步距角和细分**。初始化仅绑定地址。速度、位置、同步、停止以及读数接口见 [Emm-ZDT_x42S_V2_Driver.h](Emm-ZDT_x42S_V2_Driver.h)。

## DM-MC02 接收配置

当前工程已有标准帧电机。要同时接收 ZDT，在 CubeMX 将 FDCAN1 的 **Ext Filters Nbr** 设置为至少 1，保留已有标准过滤器。两台 ZDT 的应答均为序号 0 的扩展帧，可用一个双 ID 过滤器。在 HAL_FDCAN_Start 之前配置，在应用已有的 CAN 启动逻辑中只启动一次。此处假设扩展过滤器索引 0 空闲。

```c
#include "Emm-ZDT_x42S_V2_Driver.h"
#include "fdcan.h"

static ZDT_Emm_HandleTypeDef motors[2];

static HAL_StatusTypeDef InitStepperMotors(void)
{
  ZDT_Emm_InitTypeDef config;
  ZDT_Emm_StructInit(&config);
  config.CAN = &hfdcan1;
  for (uint8_t i = 0U; i < 2U; i++)
  {
    config.Address = i + 1U;
    if (ZDT_Emm_Init(&motors[i], &config) != HAL_OK)
    {
      return HAL_ERROR;
    }
  }
  FDCAN_FilterTypeDef filter = {0};
  filter.IdType = FDCAN_EXTENDED_ID;
  filter.FilterIndex = 0U;
  filter.FilterType = FDCAN_FILTER_DUAL;
  filter.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
  filter.FilterID1 = 0x100U;
  filter.FilterID2 = 0x200U;
  return HAL_FDCAN_ConfigFilter(&hfdcan1, &filter);
}
```

## 先读位置

执行 MX_FDCAN1_Init、InitStepperMotors，配置应用的接收通知并启动 FDCAN 后，调用 `ZDT_Emm_ReadPosition(&motors[0])`。地址 1 对应扩展 ID 0x100，发送数据为 `36 6B`。在应用统一 FIFO0 分发处用 `ZDT_Emm_DecodeReply(&motors[i], can, &header, data, &reply)` 匹配实例。reply.Code 为 0x36 且数据帧为 7 字节时读取 PositionDeg，0x35 且为 5 字节时读取 SpeedRPM。3 字节回复读取 Status，0x02 表示接受，0x9F 表示动作完成，0xE2/0xEE 表示错误。解析成功只说明帧格式正确。

## 运动调用

发送 `ZDT_Emm_Enable(&motors[0], 1U, 0U)` 后等待设备应答。低速示例为 `ZDT_Emm_SetSpeed(&motors[0], 0U, 10U, 10U, 0U)`，目标 10 RPM。停止用 `ZDT_Emm_Stop(&motors[0], 0U)`。同步位置控制时，分别给两个实例调用 SetPosition，最后一个参数置 1；确认各自缓存成功后用 `ZDT_Emm_TriggerSync(&hfdcan1)` 广播触发。广播作用于总线上所有已缓存同步命令的设备。

HAL_OK 表示整条命令已进入主控发送 FIFO。HAL_BUSY 表示可用槽位不足，本次未入队。若硬件报错中断多包发送，检查总线和设备应答后再决定是否重新发送。不要盲目重复相对运动。驱动使用 FIFO 模式，最大命令占 2 个 FIFO 槽位。手册参考 §4.2、§5.3、§5.5.11 和 §5.5.13。
