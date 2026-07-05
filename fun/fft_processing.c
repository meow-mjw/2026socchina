#include "fft_processing.h"
#include "arm_math.h"
#include <math.h>
#include <stdint.h>


/* 静态缓冲区（仅内部使用） */
static arm_rfft_fast_instance_f32 fft_inst;      // 实数FFT实例
static float32_t fft_input[FFT_SIZE * 2];        // FFT输入缓冲区（复数格式）
static float32_t fft_output[FFT_SIZE];           // FFT输出缓冲区
float hanning_window[FFT_SIZE];


void Init_Hanning_Window(void)
{
    for (int i = 0; i < FFT_SIZE; i++) {
        // 标准汉宁窗公式
        hanning_window[i] = 0.5f * (1.0f - cosf(2.0f * PI * i / (FFT_SIZE - 1)));
    }
}


/**
 * @brief 初始化FFT模块，在系统启动时调用一次
 */
void FFT_Init(void)
{
    arm_rfft_fast_init_f32(&fft_inst, FFT_SIZE);
}

/**
 * @brief 从时域数据中提取指定频率的幅度（V）
 * @param freq       目标频率（Hz）
 * @param samples    时域采样数组，长度应为FFT_SIZE
 * @return           该频率处的幅度（V）
 */
float FFT_GetAmplitude(float freq, const uint16_t *samples)
{
   
	
	uint32_t sum = 0; 
    for (int i = 0; i < FFT_SIZE; i++) {
        sum += samples[i];
    }
    // 算出直流偏置（浮点数，保留小数精度）
    float dc_offset = (float)sum / (float)FFT_SIZE; 


    // 2. 减去直流并乘汉宁窗
    for (int i = 0; i < FFT_SIZE; i++) {
        // 先把原始 ADC 数据转换为浮点数
        float raw_val = (float)samples[i];
        
        // 减去直流偏置，将信号拉回 0 轴 (纯交流)
        float ac_val = raw_val - dc_offset;
        
        // 最后乘上汉宁窗，存入 FFT 输入缓冲区
        fft_input[i] = ac_val * hanning_window[i];
    }
	
	
	arm_rfft_fast_f32(&fft_inst, fft_input, fft_output, 0);

    uint32_t start_bin = 3; 
    uint32_t end_bin = (FFT_SIZE / 2) - 1;

    // 2. 找最大值 Bin 的索引
    float max_mag_sq = 0.0f; 
    uint32_t max_bin = start_bin; 
    for (uint32_t k = start_bin; k <= end_bin; k++) {
        float real = fft_output[2 * k];
        float imag = fft_output[2 * k + 1];
        float mag_sq = real * real + imag * imag; 
        
        if (mag_sq > max_mag_sq) {
            max_mag_sq = mag_sq;
            max_bin = k;
        }
    }

     // 3. 核心：对称的三点能量求和（向左取1个，中心，向右取1个）
    float total_mag_sq = 0.0f;
    for (int offset = -1; offset <= 1; offset++) {
        uint32_t current_bin = max_bin + offset;
        // 边界保护，防止数组越界
        if (current_bin >= start_bin && current_bin <= end_bin) {
            float real = fft_output[2 * current_bin];
            float imag = fft_output[2 * current_bin + 1];
            total_mag_sq += (real * real + imag * imag);
        }
    }
    // 4. 计算幅值
    float final_mag = sqrtf(total_mag_sq);
    
   
    return (final_mag * 3.265986f) / (float)FFT_SIZE;
}

/**
 * @brief 计算增益（dB），并限幅在[-40, 0]范围内
 * @param amplitude  测量到的输出幅度（V）
 * @return           增益（dB），已限幅
 */
float FFT_ComputeGaindB(float amplitude)
{
    // 1. 致命隐患保护：防止对 0 或负数求对数
    // 1e-5f 是一个极小值，如果幅度比这个还小，说明根本没信号，直接返回底噪极限
    if (amplitude <= 1e-5f) {
        return -40.0f; 
    }

    // 2. 正确的电压增益公式 (20 * log10)
    float gain = 20.0f * log10f(amplitude / REF_AMPLITUDE);

    // 3. 屏幕显示限幅保护
    
    if (gain > 0.0f) {
        gain = 0.0f; 
    }
    
    if (gain < -40.0f) {
        gain = -40.0f;
    }

    return gain;
}


float Get_Accurate_DC_Voltage(const uint16_t *samples)
{
    float windowed_sum = 0.0f;
    float window_weight_sum = 0.0f;

    // 核心魔法：加窗求平均。彻底消灭非整数周期带来的直流波动！
    for (int i = 0; i < FFT_SIZE; i++) {
        windowed_sum += (float)samples[i] * hanning_window[i];
        window_weight_sum += hanning_window[i]; // 累加窗函数的权重
    }

    // 算出加窗后的精确 RAW 中心值
    float exact_dc_raw = windowed_sum / window_weight_sum;

    // 转换为真正的电压值 (假设 16位ADC, 3.3V参考电压)
    return (exact_dc_raw / 65535.0f) * 3.3f;
}
