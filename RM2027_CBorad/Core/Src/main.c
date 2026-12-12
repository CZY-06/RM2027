/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
#include "main.h"
#include "can.h"
#include "dma.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "RC_Control.h"
#include "classic_test.h"
#include "Board_Config.h"
#include "gimbal_test.h"
#include <stdio.h>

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

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

#if !CLASSIC_VOFA_ENABLED && RM2027_BOARD_ROLE == RM2027_ROLE_LOWER
/* Emit a 2 Hz snapshot over the keyboard UART. Feed TX without blocking control. */
static void PollSerialDiagnostics(void)
{
  static uint32_t previous;
  static char line[1536];
  static unsigned length, pos;
  if (pos < length)
  {
    if (USART1->SR & USART_SR_TXE) USART1->DR = (uint8_t)line[pos++];
    return;
  }
  uint32_t now = HAL_GetTick();
  if (now - previous < 500U) return;
  previous = now;
  RC_StateTypeDef rc = {0};
  bool online = RC_Read(&rc);
  int lx = rc.Protocol == RC_ET08 ? rc.Input.ET08.LeftX : rc.Input.DT7.LeftX;
  int ly = rc.Protocol == RC_ET08 ? rc.Input.ET08.LeftY : rc.Input.DT7.LeftY;
  int rx = rc.Protocol == RC_ET08 ? rc.Input.ET08.RightX : rc.Input.DT7.RightX;
  int count = snprintf(line, sizeof(line),
      "%s online=%u good=%lu bad=%lu uartErr=%lu lost=%lu fs=%u "
      "LX=%d LY=%d RX=%d CAN=0x%02X armed=%u src=%u vx_mm_s=%d "
      "key=%u rxKey=%u keyWait=%u stop=%u keyRx=%lu keyErr=%lu "
      "age_ms=%lu disarm=%lu why=0x%02X queued=%lu txFail=%lu "
      "txOK=%lu arbLost=%lu busErr=%lu targetRPM=[%d,%d,%d,%d] "
      "cmd=[%d,%d,%d,%d] rpm=[%d,%d,%d,%d] iFb=[%d,%d,%d,%d]\r\n",
      rc.Protocol == RC_ET08 ? "ET08" : "DT7", (unsigned)online,
      (unsigned long)rc.GoodFrames, (unsigned long)rc.BadFrames,
      (unsigned long)rc.UartErrors, (unsigned long)rc.LostFrames,
      (unsigned)rc.Failsafe, lx, ly, rx, (unsigned)classic_status.OnlineMask,
      (unsigned)classic_status.RemoteArmed, (unsigned)classic_status.Source,
      (int)(classic_status.ForwardMps * 1000.0f),
      (unsigned)classic_status.KeyboardKey, (unsigned)classic_status.KeyboardLastRx,
      (unsigned)classic_status.KeyboardWaitingForRelease, (unsigned)classic_status.Stopping,
      (unsigned long)classic_status.KeyboardRxCount, (unsigned long)classic_status.KeyboardRxErrors,
      (unsigned long)(HAL_GetTick() - rc.LastGoodTick),
      (unsigned long)classic_status.RemoteDisarms, (unsigned)classic_status.LastDisarm,
      (unsigned long)classic_status.TxQueued, (unsigned long)classic_status.TxFailed,
      (unsigned long)classic_status.TxOK, (unsigned long)classic_status.TxArbitrationLost,
      (unsigned long)classic_status.TxBusError,
      (int)classic_status.TargetRPM[0], (int)classic_status.TargetRPM[1],
      (int)classic_status.TargetRPM[2], (int)classic_status.TargetRPM[3],
      classic_status.QueuedCurrent[0], classic_status.QueuedCurrent[1],
      classic_status.QueuedCurrent[2], classic_status.QueuedCurrent[3],
      classic_status.Feedback[0].RotorRPM, classic_status.Feedback[1].RotorRPM,
      classic_status.Feedback[2].RotorRPM, classic_status.Feedback[3].RotorRPM,
      classic_status.Feedback[0].CurrentRaw, classic_status.Feedback[1].CurrentRaw,
      classic_status.Feedback[2].CurrentRaw, classic_status.Feedback[3].CurrentRaw);
  /* 保留单轮测试结果，避免 500 ms 动作结束后只看到零给定。 */
  if (count > 0 && (unsigned)count < sizeof(line) && classic_status.SingleTest.Count != 0U)
  {
    int extra = snprintf(line + count, sizeof(line) - (unsigned)count,
        "SINGLE count=%lu id=%u given=%d peakRPM=%lu peakIFb=%lu queued=%lu\r\n",
        (unsigned long)classic_status.SingleTest.Count,
        (unsigned)classic_status.SingleTest.MotorID,
        classic_status.SingleTest.GivenCurrent,
        (unsigned long)classic_status.SingleTest.PeakRPM,
        (unsigned long)classic_status.SingleTest.PeakCurrent,
        (unsigned long)classic_status.SingleTest.QueuedFrames);
    if (extra < 0 || (unsigned)extra >= sizeof(line) - (unsigned)count) return;
    count += extra;
  }
  if (count > 0 && (unsigned)count < sizeof(line))
  {
    int extra = snprintf(line + count, sizeof(line) - (unsigned)count,
        "YAW fw=PV_DIAG_1 role=1 txID=0x106 rc=%u selected=%u SB=%u online=%u armed=%u state=%u phase=%u "
        "why=0x%03lX ch5=%u sw=%u rx=%d rate_mrad_s=%d mode=%lu modeRead=%u pmaxRead=%u params=%u pmax=%.3f "
        "pos_rad=%.3f target_rad=%.3f posRaw=%u velRaw=%u frames=%lu age=%lu "
        "lastCmd=0x%02X enableReq=%lu enableTimeout=%lu pending=%u txOK=%lu txFail=%lu ESR=0x%08lX\r\n",
        (unsigned)gimbal_yaw_status.RemoteOnline,
        (unsigned)gimbal_yaw_status.Selected, (unsigned)gimbal_yaw_status.SBPosition,
        (unsigned)gimbal_yaw_status.Online, (unsigned)gimbal_yaw_status.Armed,
        (unsigned)gimbal_yaw_status.State, (unsigned)gimbal_yaw_status.Phase,
        (unsigned long)gimbal_yaw_status.BlockMask, (unsigned)gimbal_yaw_status.SwitchRaw,
        (unsigned)gimbal_yaw_status.SwitchCombined,
        gimbal_yaw_status.RightX, (int)(gimbal_yaw_status.TargetRadps * 1000.0f),
        (unsigned long)gimbal_yaw_status.MotorMode, (unsigned)gimbal_yaw_status.ModeReceived,
        (unsigned)gimbal_yaw_status.PositionMaxReceived, (unsigned)gimbal_yaw_status.ParametersReady,
        (double)gimbal_yaw_status.PositionMax, (double)gimbal_yaw_status.PositionRad,
        (double)gimbal_yaw_status.TargetRad,
        (unsigned)gimbal_yaw_status.PositionRaw, (unsigned)gimbal_yaw_status.VelocityRaw,
        (unsigned long)gimbal_yaw_status.Frames,
        (unsigned long)(HAL_GetTick() - gimbal_yaw_status.LastTick),
        (unsigned)gimbal_yaw_status.LastCommand, (unsigned long)gimbal_yaw_status.EnableRequests,
        (unsigned long)gimbal_yaw_status.EnableTimeouts,
        (unsigned)gimbal_yaw_status.TxPending,
        (unsigned long)gimbal_yaw_status.TxOK, (unsigned long)gimbal_yaw_status.TxFailed,
        (unsigned long)hcan2.Instance->ESR);
    if (extra < 0 || (unsigned)extra >= sizeof(line) - (unsigned)count) return;
    count += extra;
  }
  pos = 0U;
  length = count > 0 && (unsigned)count < sizeof(line) ? (unsigned)count : 0U;
}
#endif


/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_CAN1_Init();
  MX_USART1_UART_Init();
  MX_USART3_UART_Init();
  MX_SPI1_Init();
  MX_TIM10_Init();
  MX_CAN2_Init();
  /* USER CODE BEGIN 2 */
#if RM2027_BOARD_ROLE == RM2027_ROLE_LOWER
  RC_InitTypeDef RC_InitStructure;
  RC_StructInit(&RC_InitStructure);
  RC_InitStructure.UART = &huart3;
  RC_InitStructure.Protocol = RC_ET08;  /* 天地飞 ET08 + RF206S 选 RC_ET08。 */
  RC_InitStructure.TimeoutMs = 200U;    /* 允许短暂好帧间隔，连续 200 ms 无有效输入时停车。 */
  if (RC_Init(&RC_InitStructure) != HAL_OK) Error_Handler();
  if (Classic_TestInit(&hcan2) != HAL_OK)
  {
    Error_Handler();
  }
  if (Gimbal_YawTestInit(&hcan2) != HAL_OK)
  {
    Error_Handler();
  }
#else
  if (Gimbal_TestInit(&hcan2, &huart1) != HAL_OK)
  {
    Error_Handler();
  }
#endif

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
#if RM2027_BOARD_ROLE == RM2027_ROLE_LOWER
    RC_Poll();
    Classic_TestPoll();
    Gimbal_YawTestPoll(Classic_TestKeyboardOverride());
#if CLASSIC_VOFA_ENABLED
    Classic_VofaPoll();
#else
    PollSerialDiagnostics();
#endif
#else
    Gimbal_TestPoll();
#endif
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 6;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
