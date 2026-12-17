/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "Board_Config.h"
#ifdef CAN_AUTOBOOT
#include "auto_boot.h"
#endif
#if defined(RM2027_IMU_DIAG)
#include "Imu_Diagnostic.h"
#elif defined(RM2027_FOLD_ANGLE_TEST)
#include "Fold_Angle_Test.h"
#if defined(RM2027_UPPER_TRANSPORT)
#include "Upper_Transport.h"
#endif
#endif
#if defined(RM2027_GIMBAL_RELAY)
#include "Gimbal_Relay.h"
#endif
#if RM2027_BOARD_ROLE == RM2027_ROLE_LOWER
#include "Board/LowerBoard.h"
#else
#include "Board/UpperBoard.h"
#if defined(RM2027_FOLD_OBSERVE_TEST)
#include "Gimbal/Gimbal_App.h"
#elif defined(RM2027_SHOOT_TEST)
#include "Shoot_Observe.h"
#endif
#endif
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 1024 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  if (defaultTaskHandle == NULL) Error_Handler();
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
  (void)argument;
  /* USART1 逐字节轮询。持续执行并与空闲任务共享优先级，允许更高优先级任务抢占。 */
  vTaskPrioritySet(NULL, tskIDLE_PRIORITY);
  for (;;)
  {
#ifdef CAN_AUTOBOOT
    AutoBoot_Poll();
#endif
#if defined(RM2027_IMU_DIAG)
    ImuDiagnostic_Poll();
#elif defined(RM2027_FOLD_ANGLE_TEST)
    FoldAngle_Poll();
#if defined(RM2027_UPPER_TRANSPORT)
    UpperTransport_Poll();
#endif
#elif defined(RM2027_GIMBAL_RELAY)
#if RM2027_BOARD_ROLE == RM2027_ROLE_UPPER
    GimbalApp_Poll(false);
#endif
    GimbalRelay_Poll();
#elif RM2027_BOARD_ROLE == RM2027_ROLE_LOWER
    LowerBoard_Poll();
#else
#if !defined(RM2027_FOLD_OBSERVE_TEST)
    UpperBoard_Poll();
#endif
#if defined(RM2027_FOLD_OBSERVE_TEST)
    GimbalApp_Poll(false);
#elif defined(RM2027_SHOOT_TEST)
    ShootObserve_Poll();
#endif
#endif
  }
  /* USER CODE END StartDefaultTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

