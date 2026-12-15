#pragma once

/** @brief 给上板 CAN1 配置自动升级扩展帧过滤器。 */
void AutoBoot_Init(void);
/** @brief 从 CAN1 FIFO0 处理唤起请求或应用 CRC 查询。 */
void AutoBoot_Poll(void);
