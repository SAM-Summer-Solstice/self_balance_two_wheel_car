/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "dma.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "bsp_dbg.h"
#include "bsp_motor.h"
#include "bsp_encoder.h"
#include "bsp_mpu6050.h"
#include "bsp_battery.h"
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
/* 自检模式：限时运行，到点自动停（0 = 当前没有在跑） */
static uint32_t s_move_until = 0U;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
static void self_test_help(void);
static void self_test_loop(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static void self_test_help(void)
{
  dbg_printf("\r\n--- M0 self-test ---\r\n");
  dbg_printf("1 M1 fwd   2 M2 fwd   3 M1 rev   4 M2 rev\r\n");
  dbg_printf("s stop     e encoder(100ms)   i MPU6050\r\n");
  dbg_printf("b battery  g gray    h help\r\n");
}

static void self_test_loop(void)
{
  uint8_t ch;
  uint8_t who;
  int16_t d1;
  int16_t d2;
  uint16_t mv;
  mpu_raw_t raw;

  if (HAL_UART_Receive(&huart1, &ch, 1U, 10U) != HAL_OK)
  {
    /* 没有新命令：检查限时运行是否到点 */
    if ((s_move_until != 0U) && (HAL_GetTick() > s_move_until))
    {
      motor_stop();
      s_move_until = 0U;
      dbg_printf("[auto stop]\r\n");
    }
    return;
  }

  switch (ch)
  {
    case '1':
      motor_set(200, 0);
      s_move_until = HAL_GetTick() + 2000U;
      dbg_printf("M1 fwd 20%%\r\n");
      break;

    case '2':
      motor_set(0, 200);
      s_move_until = HAL_GetTick() + 2000U;
      dbg_printf("M2 fwd 20%%\r\n");
      break;

    case '3':
      motor_set(-200, 0);
      s_move_until = HAL_GetTick() + 2000U;
      dbg_printf("M1 rev 20%%\r\n");
      break;

    case '4':
      motor_set(0, -200);
      s_move_until = HAL_GetTick() + 2000U;
      dbg_printf("M2 rev 20%%\r\n");
      break;

    case 's':
      motor_stop();
      s_move_until = 0U;
      dbg_printf("stop\r\n");
      break;

    case 'e':
      encoder_read_delta(&d1, &d2);          /* 先清掉历史增量 */
      HAL_Delay(100U);
      encoder_read_delta(&d1, &d2);
      dbg_printf("enc 100ms: M1=%d M2=%d\r\n", d1, d2);
      break;

    case 'i':
      who = mpu_whoami();
      if (who == MPU_WHOAMI_VAL)
      {
        if (mpu_read_raw(&raw) == 0U)
        {
          dbg_printf("a=%d,%d,%d  g=%d,%d,%d  t=%d\r\n",
                     raw.ax, raw.ay, raw.az, raw.gx, raw.gy, raw.gz, raw.temp);
        }
        else
        {
          dbg_printf("read raw fail\r\n");
        }
      }
      else
      {
        dbg_printf("I2C no ack (WHO_AM_I=0x%02X)\r\n", who);
      }
      break;

    case 'b':
      mv = battery_mv();
      dbg_printf("bat %u mV (%u.%02u V)\r\n", mv, mv / 1000U, (mv % 1000U) / 10U);
      break;

    case 'g':
      dbg_printf("gray PA8=%d PB5=%d\r\n",
                 (int)HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_8),
                 (int)HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_5));
      break;

    case 'h':
    case '?':
      self_test_help();
      break;

    default:
      break;
  }
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */
  uint8_t who = 0U;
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
  MX_TIM1_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_TIM4_Init();
  MX_USART1_UART_Init();
  MX_USART3_UART_Init();
  MX_ADC1_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */
  /* ---- M0 自检：只做硬件通路验证，不含控制算法 ---- */
  battery_init();     /* ADC 校准，必须在第一次读 PA0 之前 */
  motor_init();       /* TIM2 CH3/CH4 启动，占空比 0 */
  encoder_init();     /* TIM3/TIM4 编码器启动，计数清零 */
  /* HAL_TIM_Base_Start_IT(&htim1);   5 ms 控制节拍留到 M3 直立环再开 */

  dbg_printf("\r\n\r\nBalanceCar M0 self-test\r\n");

  who = mpu_init();
  if (who == MPU_WHOAMI_VAL)
  {
    dbg_printf("MPU6050 init OK\r\n");
  }
  else if (who == 0U)
  {
    dbg_printf("MPU6050 no ack: check PB8/PB9 pull-up, module socket\r\n");
  }
  else
  {
    dbg_printf("MPU6050 bad ID: WHO_AM_I=0x%02X\r\n", who);
  }

  self_test_help();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    self_test_loop();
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
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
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

#ifdef  USE_FULL_ASSERT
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

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
