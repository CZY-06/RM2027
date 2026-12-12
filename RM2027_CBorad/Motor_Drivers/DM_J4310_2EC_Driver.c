/**
  * @file    DM_J4310_2EC_Driver.c
  * @brief   绑定 DM-J4310-2EC 各控制模式实例的发送与反馈地址。
  */
#include "DM_J4310_2EC_Driver.h"

/**
  * @brief  填写速度模式配置默认值，调用者随后填写总线和实物地址。
  * @param  InitStruct 接收默认值的配置结构体。
  * @retval None
  */
void DMJ4310_StructInit(DMJ4310_InitTypeDef *InitStruct)
{
  if (InitStruct != NULL)
  {
    InitStruct->CAN = NULL;
    InitStruct->MotorID = 1U;
    InitStruct->MasterID = 0U;
    InitStruct->ControlMode = DM_MODE_VELOCITY;
  }
}

/**
  * @brief  初始化实例的 CAN 地址。使能命令由应用层单独发送。
  * @param  Motor 调用者分配的实例。
  * @param  InitStruct 与驱动器设置一致的总线和地址。
  * @retval HAL_OK 成功。HAL_ERROR 指针无效或地址无法编码为标准帧。
  */
HAL_StatusTypeDef DMJ4310_Init(DMJ4310_HandleTypeDef *Motor,
                              const DMJ4310_InitTypeDef *InitStruct)
{
  if ((Motor == NULL) || (InitStruct == NULL) || (InitStruct->CAN == NULL) ||
      (InitStruct->MasterID > 0x7FFU))
  {
    return HAL_ERROR;
  }
  DM_ControlModeTypeDef mode = InitStruct->ControlMode;
  if (mode == DM_MODE_DEFAULT) mode = DM_MODE_VELOCITY;
  uint16_t commandID = DM_CommandID(mode, InitStruct->MotorID);
  if (commandID == 0xFFFFU)
  {
    return HAL_ERROR;
  }
  Motor->ControlMode = mode;
  Motor->CAN = InitStruct->CAN;
  Motor->MotorID = InitStruct->MotorID;
  Motor->CommandID = commandID;
  Motor->FeedbackID = InitStruct->MasterID;
  return HAL_OK;
}

/**
  * @brief  绑定位置速度模式实例，控制模式需已在驱动器中设置。
  * @param  Motor 调用者分配的实例。
  * @param  InitStruct 与驱动器设置一致的总线和地址。
  * @retval HAL_OK 配置成功，HAL_ERROR 参数无效。
  */
HAL_StatusTypeDef DMJ4310_PositionVelocityInit(DMJ4310_HandleTypeDef *Motor,
                                              const DMJ4310_InitTypeDef *InitStruct)
{
  if (InitStruct == NULL) return HAL_ERROR;
  DMJ4310_InitTypeDef config = {
    .CAN = InitStruct->CAN,
    .MotorID = InitStruct->MotorID,
    .MasterID = InitStruct->MasterID,
    .ControlMode = DM_MODE_POSITION_VELOCITY
  };
  return DMJ4310_Init(Motor, &config);
}
