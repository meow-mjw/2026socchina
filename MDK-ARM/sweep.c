#include "sweep.h"
#include "fft_processing.h"       // FFT处理
#include "adc_interface.h"       // 提供 ADC 采集函数声明
#include <math.h>
#include "adc.h" 
#include <stdint.h>
#include "usart.h"
#include "boxing.h"
#include "wavegen.h"
#include "tjctrl.h"
#include "identify_type.h"



static uint16_t adc_buffer[FFT_SIZE];// FFT_SIZE 在 fft_processing.h 中定义\

static float gain_db_buffer[SWEEP_POINTS]; 
/**
 * @brief 执行频幅特性扫频 
思路，扫频先测U_total，再扫频测U_open，最后取对应值计算
 */

void SweepAndDisplay(void)
{
    
    float amplitude, gain_db, raw_amplitude;

    // 1. 预先计算对数步长
    float log_start = log10f(SWEEP_START_FREQ);
    float log_end   = log10f(SWEEP_END_FREQ);
    float log_step  = (log_end - log_start) / (SWEEP_POINTS - 1);
    
    // 2. 清空屏幕波形
    Display_ClearWave();
	Init_Hanning_Window();

    // 3. 逐点扫频
    for (int i = 0; i < SWEEP_POINTS; i++) {
        // 当场计算当前频点
        float log_freq = log_start + i * log_step;
        float freq = powf(10.0f, log_freq);
        
		
		float update_freq=freq*1000.0f;
        // 3.1 设置频率
        Set_Sine_Frequency(update_freq, 240000000);

        uint8_t current_gain_idx = 3; 
        float current_gain_factor = 1.0f;


        // 3.2 等待信号稳定
        HAL_Delay(30);

        // 3.3 采集 ADC 数据 
        ADC_StartDMA2((uint32_t *)adc_buffer, FFT_SIZE);
        
        while (adc_done_flag2 == 0);
		  
		 
        // 3.4 FFT 提取幅度并计算增益
        raw_amplitude = FFT_GetAmplitude(freq, (uint16_t *)adc_buffer);
        
        amplitude = raw_amplitude;
        
        gain_db = FFT_ComputeGaindB(amplitude);

        // 3.5 发送到串口屏
        Display_Add_dBPoint(gain_db);
		
		
		gain_db_buffer[i] = gain_db;
    }
	CircuitType_t result = Identify_Circuit_Type(gain_db_buffer, log_step);

    Display_Circuit_Result(result);
}


/**
 * @brief  清空淘晶驰屏幕上的波形 (在每次开始新一轮扫频前调用)
 */
void Display_ClearWave(void)
{
    // 假设你的波形控件叫 s0，通道是 0
    HAL_UART_Transmit_Str(&huart1, "cle s1.id,0");
}



