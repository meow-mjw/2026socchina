#ifndef FFT_PROCESSING_H
#define FFT_PROCESSING_H

#ifdef __cplusplus
extern "C" {
#endif
#define DMA_SIZE        2000 	
#define FFT_SIZE        4096            // FFT点数（必须是2的幂）
#define SAMPLE_RATE     409556.31f    // 采样率（Hz），需与ADC实际配置一致
#define REF_AMPLITUDE   32768.0f            // adc满量程输入（控制dds输出幅度0-3.3v)	

	
#include <stdint.h>
/* ---------------------------------------------------------------------- */
void Init_Hanning_Window(void);
void FFT_Init(void);
float FFT_GetAmplitude(float freq, const uint16_t *samples);
float FFT_ComputeGaindB(float amplitude);
float Get_Accurate_DC_Voltage(const uint16_t *samples);
#ifdef __cplusplus
}
#endif

#endif /* FFT_PROCESSOR_H */