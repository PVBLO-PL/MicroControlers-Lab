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
#include "adc.h"
#include "dac.h"
#include "eth.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "usb_otg.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "arm_math.h"
#include <string.h>
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define IIR_NUM_STAGES 1
#define FIR_NUM_TAPS 25
#define BLOCK_SIZE 1
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
/* Macierze dyskretnego modelu (fn = 5 Hz, xi = 0.1, k = 1, dt = 5 ms) */
float32_t Ad_data[4] = {0.9878162f, 0.0049021f, -4.8381391f, 0.9570157f};
float32_t Bd_data[2] = {0.0121838f, 4.8381391f};
float32_t Cd_data[2] = {1.0f, 0.0f};
float32_t Dd_data[1] = {0.0f};

/* Wektor stanu i bufory pomocnicze */
float32_t x_data[2]      = {0.0f, 0.0f};
float32_t Ax_data[2]     = {0.0f, 0.0f};
float32_t Bu_data[2]     = {0.0f, 0.0f};
float32_t x_next_data[2] = {0.0f, 0.0f};

float32_t Cx_data[1]     = {0.0f};
float32_t Du_data[1]     = {0.0f};
float32_t y_data[1]      = {0.0f};

/* Instancje macierzy CMSIS-DSP */
arm_matrix_instance_f32 Ad, Bd, Cd, Dd;
arm_matrix_instance_f32 x, Ax, Bu, x_next;
arm_matrix_instance_f32 Cx, Du, y;

/* Zmienne globalne do podglądu w debuggerze / na wykresie */
volatile float32_t LTI_input  = 1.0f;
volatile float32_t LTI_output = 0.0f;
volatile uint32_t LTI_output_ADC = 0;
uint32_t step_counter = 0;
uint8_t uart_buffer[100];
volatile uint32_t adc_val = 0;
volatile uint8_t sampleReady = 0; // Flaga gotowości próbki do wysłania przez UART

//----------------------------
volatile uint8_t zad = 2; // 1 - LTI, 2 - Filtry
//----------------------------

/* Współczynniki filtru Butterwortha */
float32_t iir_coeffs[5 * IIR_NUM_STAGES] = {
    0.02008337f, 0.04016673f, 0.02008337f, 1.56101808f, -0.64135154f
};
float32_t fir_coeffs[FIR_NUM_TAPS] = {
    -0.00135774f, -0.00093126f, 0.00000000f, 0.00255460f, 0.00789185f,
    0.01685666f, 0.02965768f, 0.04567107f, 0.06343449f, 0.08084925f,
    0.09555468f, 0.10539249f, 0.10885246f, 0.10539249f, 0.09555468f,
    0.08084925f, 0.06343449f, 0.04567107f, 0.02965768f, 0.01685666f,
    0.00789185f, 0.00255460f, 0.00000000f, -0.00093126f, -0.00135774f
};
/* Bufor stanu filtru (4 zmienne float32_t na każdą sekcję biquad) */
float32_t iir_state[4 * IIR_NUM_STAGES] = {0.0f};
float32_t fir_state[FIR_NUM_TAPS + BLOCK_SIZE - 1] = {0.0f};

arm_fir_instance_f32 fir_instance;
/* Instancja filtru IIR CMSIS-DSP */
arm_biquad_casd_df1_inst_f32 iir_instance;
/* Zmienne sygnałów i komunikacji z Teleplot */
volatile float32_t ADC_light  = 0.0f;
volatile float32_t IIR_output = 0.0f;
volatile float32_t FIR_output = 0.0f;
volatile uint8_t sample_ready = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MPU_Config(void);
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

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MPU Configuration--------------------------------------------------------*/
  MPU_Config();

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
  MX_ETH_Init();
  MX_I2C1_Init();
  MX_USART3_UART_Init();
  MX_USB_OTG_FS_PCD_Init();
  MX_ADC1_Init();
  MX_DAC_Init();
  MX_TIM6_Init();
  /* USER CODE BEGIN 2 */
  arm_mat_init_f32(&Ad,     2, 2, Ad_data);
  arm_mat_init_f32(&Bd,     2, 1, Bd_data);
  arm_mat_init_f32(&Cd,     1, 2, Cd_data);
  arm_mat_init_f32(&Dd,     1, 1, Dd_data);

  arm_mat_init_f32(&x,      2, 1, x_data);
  arm_mat_init_f32(&Ax,     2, 1, Ax_data);
  arm_mat_init_f32(&Bu,     2, 1, Bu_data);
  arm_mat_init_f32(&x_next, 2, 1, x_next_data);

  arm_mat_init_f32(&Cx,     1, 1, Cx_data);
  arm_mat_init_f32(&Du,     1, 1, Du_data);
  arm_mat_init_f32(&y,      1, 1, y_data);

  if (zad == 1)
  {
    HAL_DAC_Start(&hdac, DAC_CHANNEL_1);
  }

  arm_biquad_cascade_df1_init_f32(&iir_instance, IIR_NUM_STAGES, iir_coeffs, iir_state);
  arm_fir_init_f32(&fir_instance, FIR_NUM_TAPS, fir_coeffs, fir_state, BLOCK_SIZE);
  HAL_TIM_Base_Start_IT(&htim6);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    if (zad == 1)
    {
      if (sampleReady)
      {
        sampleReady = 0; // Reset flag
        int len = snprintf((char*)uart_buffer, sizeof(uart_buffer), ">LTI_output_ADC: %lu\r\n", LTI_output_ADC);
        HAL_UART_Transmit(&huart3, uart_buffer, len, 10);
      }
    }

    else if (zad == 2)
    {
      if (sample_ready)
      {
        sample_ready = 0; // Reset flag
        int32_t adc_mv = (int32_t)((ADC_light * 3300.0f) / 4095.0f);
        int32_t iir_mv = (int32_t)((IIR_output * 3300.0f) / 4095.0f);
        int32_t fir_mv = (int32_t)((FIR_output * 3300.0f) / 4095.0f);

        int len = snprintf((char*)uart_buffer, sizeof(uart_buffer), ">ADC_light:%ld\n>IIR_output:%ld\n>FIR_output:%ld\n",
                          adc_mv, iir_mv, fir_mv);
        HAL_UART_Transmit(&huart3, uart_buffer, len, 10);
      }
    }
  }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
}
  /* USER CODE END 3 */

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure LSE Drive Capability
  */
  HAL_PWR_EnableBkUpAccess();

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_BYPASS;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 72;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 3;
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
}

/* USER CODE BEGIN 4 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6)
    {
      if (zad == 1)
      {
        /* 1. Zmiana sygnału wejściowego co 2 s (400 próbek * 5 ms = 2000 ms) */
        if (step_counter >= 400)
        {
            step_counter = 0;
            LTI_input = (LTI_input > 0.5f) ? 0.0f : 1.0f;
        }
        step_counter++;

        /* 2. Wyznaczenie wyjścia: y[k] = Cd * x[k] + Dd * u[k] */
        arm_mat_mult_f32(&Cd, &x, &Cx);
        arm_mat_scale_f32(&Dd, LTI_input, &Du);
        arm_mat_add_f32(&Cx, &Du, &y);
        LTI_output = y_data[0];

        /* 3. Aktualizacja stanu: x[k+1] = Ad * x[k] + Bd * u[k] */
        arm_mat_mult_f32(&Ad, &x, &Ax);
        arm_mat_scale_f32(&Bd, LTI_input, &Bu);
        arm_mat_add_f32(&Ax, &Bu, &x_next);

        /* 4. Przepisanie nowego stanu x[k+1] -> x[k] */
        memcpy(x_data, x_next_data, sizeof(x_data));

        /* 5. Opcjonalnie: wystawienie na DAC (skalowanie: 1.0 jednostki = 1.5 V, aby przeregulowanie ~1.73 nie obcięło sygnału przy 3.3 V) */
        float32_t dac_voltage = 1.2f + (LTI_output * 1.0f); // Zakładamy, że LTI_output jest w zakresie 0.0 - 1.0
        if (dac_voltage > 3.3) dac_voltage = 3.3; // Ograniczenie do maksymalnego napięcia DAC
        if (dac_voltage < 0.0) dac_voltage = 0.0; // Ograniczenie do minimalnego napięcia DAC
        uint32_t dac_val = (uint32_t)((dac_voltage / 3.3f) * 4095); // Skalowanie do wartości DAC (12-bit)
        HAL_DAC_SetValue(&hdac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, dac_val);
    

        HAL_ADC_Start(&hadc1);
        HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY);
        LTI_output_ADC = HAL_ADC_GetValue(&hadc1);
        sampleReady = 1; // Flaga gotowości próbki do wysłania przez UART
      }

      else if (zad == 2)
      {
        HAL_ADC_Start(&hadc1);
        if (HAL_ADC_PollForConversion(&hadc1, 2) == HAL_OK)
        {
            uint32_t adc_raw = HAL_ADC_GetValue(&hadc1);
            ADC_light = (float32_t)adc_raw;

            /* Filtracja pojedynczej próbki (blockSize = 1) */
            float32_t in_sample  = ADC_light;
            float32_t iir_out = 0.0f;
            float32_t fir_out = 0.0f;
            arm_biquad_cascade_df1_f32(&iir_instance, &in_sample, &iir_out, 1);
            arm_fir_f32(&fir_instance, &in_sample, &fir_out, 1);

            IIR_output   = iir_out;
            FIR_output   = fir_out;
            sample_ready = 1;
        }
      }
    }
}
/* USER CODE END 4 */

 /* MPU Configuration */

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0x0;
  MPU_InitStruct.Size = MPU_REGION_SIZE_4GB;
  MPU_InitStruct.SubRegionDisable = 0x87;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.AccessPermission = MPU_REGION_NO_ACCESS;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

}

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
