/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "spi.h"
#include "gpio.h"
#include "MY_LIS3DSH.h"
#include <math.h>
#include <stdint.h>

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

extern SPI_HandleTypeDef hspi1;

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define LIS_CS_PORT GPIOE
#define LIS_CS_PIN  GPIO_PIN_3
#define LED_PORT GPIOD
#define LED_PIN  GPIO_PIN_13

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

#define SAMPLE_MS 20
#define IIR_ALPHA 0.25f
#define BASELINE_ALPHA 0.01f
#define MOVEMENT_THRESHOLD 6.0f   /* threshold in LSB (signed 8-bit units) - tune it */
#define MOVEMENT_CONFIRM_CNT 2
#define NO_MOVEMENT_CONFIRM_CNT 8

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

volatile int8_t dbg_rx=0, dbg_ry=0, dbg_rz=0;
volatile float dbg_fx=0.0f, dbg_fy=0.0f, dbg_fz=0.0f, dbg_delta=0.0f;
volatile uint8_t dbg_who = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void MX_GPIO_Init(void);
void MX_SPI1_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  //  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13, GPIO_PIN_SET);
  MX_SPI1_Init();

  /* init sensor */
  LIS302DL_Init(&hspi1, LIS_CS_PORT, LIS_CS_PIN);
  HAL_Delay(20);

  /* read WHO_AM_I for sanity */
  dbg_who = LIS302DL_ReadReg(0x0F); /* expected 0x3B for LIS302DL per datasheet. */
  /* quick LED blink to show board ok */
  HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_SET);
  HAL_Delay(300);
  HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_RESET);

  /* initial read */
  int8_t rx=0, ry=0, rz=0;
  float fx=0, fy=0, fz=0, base_x=0, base_y=0, base_z=0;
  if (LIS302DL_ReadXYZ(&rx, &ry, &rz) == HAL_OK) {
    fx = (float)rx; fy = (float)ry; fz = (float)rz;
  }
  base_x = fx; base_y = fy; base_z = fz;

  dbg_rx = rx; dbg_ry = ry; dbg_rz = rz;
  dbg_fx = fx; dbg_fy = fy; dbg_fz = fz;

  uint8_t movement_cnt = 0, nomov_cnt = 0, led_on = 0;

  while (1) {
     HAL_Delay(SAMPLE_MS);

     if (LIS302DL_ReadXYZ(&rx,&ry,&rz) != HAL_OK) {
       /* SPI read failed: toggle LED quickly to indicate comms problem */
       HAL_GPIO_TogglePin(LED_PORT, LED_PIN);
       HAL_Delay(100);
       HAL_GPIO_TogglePin(LED_PORT, LED_PIN);
       continue;
     }

     /* Оновлення debug-змінних (видно в Expressions) */
     dbg_rx = rx; dbg_ry = ry; dbg_rz = rz;

     /* Фільтр */
     fx = IIR_ALPHA * (float)rx + (1.0f - IIR_ALPHA) * fx;
     fy = IIR_ALPHA * (float)ry + (1.0f - IIR_ALPHA) * fy;
     fz = IIR_ALPHA * (float)rz + (1.0f - IIR_ALPHA) * fz;

     /* baseline */
     base_x = BASELINE_ALPHA * fx + (1.0f - BASELINE_ALPHA) * base_x;
     base_y = BASELINE_ALPHA * fy + (1.0f - BASELINE_ALPHA) * base_y;
     base_z = BASELINE_ALPHA * fz + (1.0f - BASELINE_ALPHA) * base_z;

     dbg_fx = fx; dbg_fy = fy; dbg_fz = fz;

     float dx = fx - base_x;
     float dy = fy - base_y;
     float dz = fz - base_z;
     float delta = sqrtf(dx*dx + dy*dy + dz*dz);
     dbg_delta = delta;


     /* TEMP: послідовна серія зупинок для тестування — вставити замість infinite loop патчу */
     for (int i = 0; i < 8; ++i) {
         if (LIS302DL_ReadXYZ(&rx, &ry, &rz) == HAL_OK) {
             dbg_rx = rx; dbg_ry = ry; dbg_rz = rz;
             fx = IIR_ALPHA * (float)rx + (1.0f - IIR_ALPHA) * fx;
             fy = IIR_ALPHA * (float)ry + (1.0f - IIR_ALPHA) * fy;
             fz = IIR_ALPHA * (float)rz + (1.0f - IIR_ALPHA) * fz;
             dbg_fx = fx; dbg_fy = fy; dbg_fz = fz;
             float dx = fx - base_x;
             float dy = fy - base_y;
             float dz = fz - base_z;
             dbg_delta = sqrtf(dx*dx + dy*dy + dz*dz);
         }

         /* даємо час змінити положення плати перед зупинкою (якщо треба) */
         HAL_Delay(300);

         /* зупиняємось тут — відлагоджувач спрацює BKPT; після Resume виконання піде до наступного i */
     }
     /* Після серії зупинок продовжуємо звичайний цикл або повертаємось у while(1) */


     /* Перевірка умови руху */
     if (delta > MOVEMENT_THRESHOLD) {
       movement_cnt++; nomov_cnt = 0;
     } else {
       nomov_cnt++;
       if (nomov_cnt > 10) movement_cnt = 0;
     }

     if (!led_on && movement_cnt >= MOVEMENT_CONFIRM_CNT) {
       HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_SET);
       led_on = 1; movement_cnt = 0; nomov_cnt = 0;
     }
     if (led_on && nomov_cnt >= NO_MOVEMENT_CONFIRM_CNT) {
       HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_RESET);
       led_on = 0; nomov_cnt = 0;
     }
   }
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 144;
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

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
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
