#ifndef ADC_INTERFACE_H
#define ADC_INTERFACE_H

#include <stdint.h>
extern volatile uint8_t adc_done_flag1;
extern volatile uint8_t adc_done_flag2;


void ADC_StartDMA(uint32_t *buffer, uint16_t size);
void ADC_StartDMA2(uint32_t *buffer, uint16_t size);

uint8_t ADC_IsComplete(void);
#endif

