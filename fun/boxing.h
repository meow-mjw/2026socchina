#ifndef __BOXING_H
#define __BOXING_H

#include <stdint.h>


#define DISPLAY_MAX_SCALE 200
#define DISPLAY_MAX_SCALE2 204

void Display_AddwavePoint(uint32_t val);
void Display_Add_dBPoint(float val);

uint16_t gain_to_y(float gain_dB);
uint16_t val_to_y(uint16_t y);


#endif 
