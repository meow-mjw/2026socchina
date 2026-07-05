#ifndef __WAVEGEN_H
#define __WAVEGEN_H

#include <stdint.h>


#define POINTS_PER_CYCLE  1024  // 一个正弦波周期的点数，点越多波形越平滑
#define DAC_MAX_VALUE     4095.0f // 
#define VREF              3.3f    // 参考电压




void Generate_Sine_Wave(float vpp, float offset);
void Set_Sine_Frequency(float freq, uint32_t timer_clock_freq);
float Apply_Vpp_Calibration(float target_vpp);
extern uint16_t sine_wave_buffer[POINTS_PER_CYCLE];

#endif 
