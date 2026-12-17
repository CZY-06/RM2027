/**
  * @file    Classic_App.c
  * @brief   四轮全向底盘应用入口，转交执行层处理。
  */
#include "Classic_App.h"
#if defined(RM2027_HEADING_TUNE)
#include "Pid_Tune_Diagnostics.h"
#endif
#include "Classic/Chassis_Wheels.h"
#include "Board_Config.h"

/**
  * @brief  绑定四个轮电机并初始化 CAN2 接收。
  * @param  can 已初始化的底盘 CAN2。
  * @retval 底盘执行层的 HAL 初始化结果。
  */
HAL_StatusTypeDef ClassicApp_Init(CAN_HandleTypeDef *can)
{
  return Classic_TestInit(can);
}

/**
  * @brief  轮询遥控、键盘、四轮速度闭环和停止请求。
  * @retval None
  */
void ClassicApp_Poll(void)
{
  Classic_TestPoll();
}

/**
  * @brief  读取底盘对输入设备的接管状态。
  * @retval true 表示键盘、急停或单轮测试正在接管。
  */
bool ClassicApp_KeyboardOverride(void)
{
  return Classic_TestKeyboardOverride();
}

/**
  * @brief  按工程配置轮询 UART1 文本诊断或 VOFA 波形输出。
  * @retval None
  */
void ClassicApp_Report(void)
{
#if defined(RM2027_HEADING_TUNE)
  PidTuneDiagnostics_Poll();
#elif CLASSIC_VOFA_ENABLED
  Classic_VofaPoll();
#elif RM2027_BOARD_ROLE == RM2027_ROLE_LOWER
  ClassicDiagnostics_Poll();
#endif
}
