#ifndef __TJCTRL_H__
#define __TJCTRL_H__

#include "main.h" 
#include <stdio.h>
#include <stdint.h>
#include <string.h>



extern volatile uint8_t  flag_update_freq;

extern volatile float new_freq_val;

extern volatile uint8_t  flag_update_val;
extern volatile float  new_vpp_val;

extern volatile uint8_t  flag_update_amfreq;

extern volatile uint8_t  sweep;

/* º¯ÊýÉùÃ÷ */

void TJC_UART_Rx_Handler(uint8_t byte);
void TJC_Process_Packet(uint8_t type1);
void HAL_UART_Transmit_Str(UART_HandleTypeDef *huart, char *str);


#endif /* __DDS_SPI_H__ */
