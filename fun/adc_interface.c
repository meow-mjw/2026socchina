#include "adc_interface.h"
#include "adc.h"  // HAL 生成的 ADC 头文件
#include "tim.h"
volatile uint8_t adc_done_flag1 = 0;
volatile uint8_t adc_done_flag2 = 0;


void ADC_StartDMA(uint32_t *buffer, uint16_t size)
{
	//__HAL_ADC_CLEAR_FLAG(&hadc1, ADC_FLAG_OVR);
    adc_done_flag1 = 0;
    HAL_ADC_Start_DMA(&hadc1, (uint32_t*)buffer, size);
}


void ADC_StartDMA2(uint32_t *buffer, uint16_t size)
{
	//__HAL_ADC_CLEAR_FLAG(&hadc1, ADC_FLAG_OVR);
    adc_done_flag2 = 0;
    HAL_ADC_Start_DMA(&hadc2, (uint32_t*)buffer, size);
}





uint8_t ADC_IsComplete(void)
{
    return adc_done_flag1;
}



