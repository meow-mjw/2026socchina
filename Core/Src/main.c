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
#include "dma.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <stdlib.h>
#include "tjctrl.h"
#include <string.h>
#include "freq_capture.h"
#include "fft_processing.h"
#include "boxing.h"
#include "math.h"
#include "wavegen.h"
#include "adc_interface.h"
#include "sweep.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */


uint16_t adc_buffer1[adc_buffer_size];
uint16_t adc_buffer2[adc_buffer_size];


/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
#define RX_BUF_SIZE     20

uint8_t rx_buffer[20];
uint8_t rx_data;
uint8_t rx_index = 0;
uint8_t rx_flag = 0;


extern volatile uint8_t  flag_update_val ;
extern volatile uint8_t  flag_update_freq;
extern volatile uint8_t  flag_update_vpp;
extern volatile uint8_t  flag_rx_complete ;
extern volatile uint8_t  g_cmd_type1 ;


extern volatile float new_vpp_val;
extern volatile float new_freq_val;




/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void PeriphCommonClock_Config(void);
static void MPU_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc)
{
    if(hadc->Instance == ADC1) {
		adc_done_flag1=1;
    }
	if (hadc->Instance == ADC2) {
        
		adc_done_flag2= 1;
    }
}



void HAL_ADC_ErrorCallback(ADC_HandleTypeDef *hadc)
{
    // 如果在这里断点停住了，说明 ADC 或 DMA 发生了错误
    // 最常见的就是 DMA 访问了非法地址（如 DTCM）
    __NOP(); 
}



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

  /* Configure the peripherals common clocks */
  PeriphCommonClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_USART1_UART_Init();
  MX_USART3_UART_Init();
  MX_ADC1_Init();
  MX_TIM1_Init();
  MX_TIM2_Init();
  MX_TIM5_Init();
  MX_DAC1_Init();
  MX_TIM3_Init();
  MX_TIM6_Init();
  MX_ADC2_Init();
  /* USER CODE BEGIN 2 */
	
	
	HAL_TIM_Base_Start(&htim1);
	HAL_TIM_Base_Start(&htim2);
	HAL_TIM_Base_Start(&htim3);
	
	
	HAL_TIM_IC_Start_IT(&htim5, TIM_CHANNEL_1);
	
	//HAL_UART_Receive_IT(&huart3, &rx_data, 1);
	HAL_UART_Receive_IT(&huart1, &rx_data, 1);
	
	HAL_ADCEx_Calibration_Start(&hadc1, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED);
	HAL_ADCEx_Calibration_Start(&hadc2, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED);

	FFT_Init();
	Init_Hanning_Window();
	
	
	Freq_Measure_Init();
	
	HAL_Delay(10); 
	
	float th_real=Apply_Vpp_Calibration(3.3f);
	Generate_Sine_Wave(th_real, 1.65f);

	// 2. 启动 DAC 的 DMA 传输
	HAL_DAC_Start_DMA(&hdac1, DAC_CHANNEL_2, (uint32_t*)sine_wave_buffer, POINTS_PER_CYCLE, DAC_ALIGN_12B_R);

	// 3. 启动触发定时器 
	// 设置初始频率为 1000 Hz (1kHz)
	Set_Sine_Frequency(100000.0f, 240000000);



  //Update_DDS_Frequency(target_frequency);
	/* USER CODE BEGIN 2 */
	//uint32_t last_ui_update_tick = 0; // 用于非阻塞延时的记录变量
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	
      // ==========================================
      // 任务 2：高优先级 硬件响应
      // ==========================================
      if(flag_rx_complete)
      {
          flag_rx_complete = 0;
          TJC_Process_Packet(g_cmd_type1);
      }
      
 

		  
		  
	if(flag_update_val)
      {
          flag_update_val = 0;
		  int max=0;
		  int min=65535;
		  float current_vpp =3.3;
          ADC_StartDMA((uint32_t*)adc_buffer1, adc_buffer_size);
          
		  
		  while(!adc_done_flag1);
		  
		  adc_done_flag1=0;
			  
		  for(uint32_t i=0;i<adc_buffer_size;i++)
		  {
			
			if (adc_buffer1[i]<=min) min=adc_buffer1[i];
			if (adc_buffer1[i]>=max) max=adc_buffer1[i];  
			
			  
			float data_signal=(float)(adc_buffer1[i]*3.34f)/65535.0f;
			printf("%.3f\n",data_signal);  
			  
			  
			Display_AddwavePoint(adc_buffer1[i]);

		  }
		  current_vpp=(float)(max-min)*3.34f/65535.0f;
		  
          float current_real_freq = roundf((float)Signal_Frequency);
          // 【防坑 1】：数组必须开大！32个字节非常容易越界踩坏内存！
          char res_str[64]; 
          
         
          sprintf(res_str, "page0.t3.txt=\"%.2f\"", current_vpp);
          
          // (注：假设你的 HAL_UART_Transmit_Str 函数内部会自动发送 3 个 0xFF)
          HAL_UART_Transmit_Str(&huart1, res_str);
		  
		  char res_str1[64]; 
          
          
          sprintf(res_str1, "page0.t2.txt=\"%.2f\"", current_real_freq);
          

          HAL_UART_Transmit_Str(&huart1, res_str1);
		  
		  
		 
		  
      }
	  
	  
	  
	  
		  
	if(flag_update_vpp)
      {
          flag_update_vpp = 0;
		  
          
        float update_vpp =new_vpp_val ;
		
		  
		float calib_vpp = Apply_Vpp_Calibration(update_vpp);
		
		  
		Generate_Sine_Wave(calib_vpp, 1.65f);
          
         
      }
	 
      
      if(flag_update_freq)
      {
          flag_update_freq = 0;
          float update_freq = new_freq_val*1000.0f;
		  Set_Sine_Frequency(update_freq, 240000000);

      }
	  
	  
	  if(flag_update_amfreq)
	  {
		 flag_update_amfreq = 0;
		  
		 SweepAndDisplay();

	  
	  
	  
	  }
		  
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
 
   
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

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 5;
  RCC_OscInitStruct.PLL.PLLN = 192;
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 5;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_2;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief Peripherals Common Clock Configuration
  * @retval None
  */
void PeriphCommonClock_Config(void)
{
  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

  /** Initializes the peripherals clock
  */
  PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInitStruct.PLL2.PLL2M = 2;
  PeriphClkInitStruct.PLL2.PLL2N = 12;
  PeriphClkInitStruct.PLL2.PLL2P = 2;
  PeriphClkInitStruct.PLL2.PLL2Q = 2;
  PeriphClkInitStruct.PLL2.PLL2R = 2;
  PeriphClkInitStruct.PLL2.PLL2RGE = RCC_PLL2VCIRANGE_3;
  PeriphClkInitStruct.PLL2.PLL2VCOSEL = RCC_PLL2VCOMEDIUM;
  PeriphClkInitStruct.PLL2.PLL2FRACN = 0;
  PeriphClkInitStruct.AdcClockSelection = RCC_ADCCLKSOURCE_PLL2;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */


void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if(huart->Instance == USART1)
    {
       TJC_UART_Rx_Handler(rx_data);   // 每收到一个字节，调用状态机
        
		HAL_UART_Receive_IT(&huart1, &rx_data, 1);
    }
}


void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
		uint32_t err = huart->ErrorCode;

		
		HAL_UART_AbortReceive(huart);
		
        // 清除 ORE (Overrun) 等错误标志位
        __HAL_UART_CLEAR_OREFLAG(huart);
        __HAL_UART_CLEAR_NEFLAG(huart);
        __HAL_UART_CLEAR_FEFLAG(huart);
        __HAL_UART_CLEAR_PEFLAG(huart);
        
        // 重新开启中断接收
        HAL_UART_Receive_IT(&huart1, &rx_data, 1);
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
