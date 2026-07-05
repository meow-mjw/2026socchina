#include "wavegen.h"
#include "tim.h"
#include <math.h>
#include "dac.h"
#include "stm32h7xx_it.h"
#include "dac.h"
#include "dma.h"

uint16_t sine_wave_buffer[POINTS_PER_CYCLE];

// 当前波形参数
float current_vpp = 0.0f;
float current_offset = 1.65f; // 默认直流偏置 1.65V (使 3.3V 摆幅居中)

uint32_t current_points = 1024;


typedef struct {
    float k; // 增益系数
    float b; // 偏移系数
} Vpp_Calibration_t;

// 【2】填入我们刚才计算出的你的板子的系数
Vpp_Calibration_t g_vpp_calib = {
    .k = 1.02f,
    .b = 0.10f
};

// 【3】两点校准逆运算函数
float Apply_Vpp_Calibration(float target_vpp) {
    // 逆运算公式： corrected = (target - b) / k
    if (g_vpp_calib.k == 0.0f) return target_vpp; // 防止除0
    
    float corrected_vpp = (target_vpp - g_vpp_calib.b) / g_vpp_calib.k;
    
    // 限制范围，防止超出 DAC 物理极限
    if (corrected_vpp < 0.0f) corrected_vpp = 0.0f;
    if (corrected_vpp > 3.3f) corrected_vpp = 3.3f;
    
    return corrected_vpp;
}



void Generate_Sine_Wave(float vpp, float offset)
{
    // 安全限制：防止 Vpp + 偏置 超过 3.3V 或低于 0V 导致削波
    if ((vpp / 2.0f + offset) > VREF) vpp = (VREF - offset) * 2.0f;
    if ((offset - vpp / 2.0f) < 0.0f) vpp = offset * 2.0f;
    
    current_vpp = vpp;
    current_offset = offset;

    for (int i = 0; i < current_points; i++)
    {
        // 计算正弦值 (-1.0 到 1.0)
        float sine_val = sinf((float)i * 2.0f * 3.1415926f / (float)current_points);
        
        // 计算实际电压
        float voltage = offset + (vpp / 2.0f) * sine_val;
        
        // 将电压转换为 DAC 的数字值 
        sine_wave_buffer[i] = (uint16_t)((voltage / VREF) * DAC_MAX_VALUE);
    }
    
    // 如果 DMA 已经在运行，更新了数组内容后，数据会自动通过 DMA 输出
}

/**
 * @brief 动态设置正弦波频率
 * @param freq: 你想要的频率
 * @param timer_clock_freq: TIM6 的输入时钟频率 (例如 240000000)
 */
void Set_Sine_Frequency(float freq, uint32_t timer_clock_freq)
{
	
    if (freq == 0) return;
    
    // 1. 根据频率动态调整每周期点数，确保高频下 ARR 依然足够大
   // 2. 动态调节每周期点数（重点解决 50k-100k 的精度问题）
    if (freq < 1000.0f) {
        current_points = 256;   // 低频用多点，波形平滑
    } else if (freq < 50000.0f) {
        current_points = 128;   // 中频用 128 点
    } else {
        current_points = 32;    // 50kHz 以上果断降到 32 点！
    }
    
    // 2. 依据新的点数，重新刷新一次 DMA 缓冲区里的正弦波数据
    // 注意：需要同步将 Generate_Sine_Wave 里的 POINTS_PER_CYCLE 替换为 current_points
    Generate_Sine_Wave(current_vpp, current_offset);

    // 3. 计算定时器触发频率
    float timer_overflow_freq = freq * (float)current_points;
    
    // 4. 【核心修复】：加入 0.5f 实现四舍五入，消除截断带来的固有偏差
    uint32_t arr = (uint32_t)((timer_clock_freq / timer_overflow_freq) + 0.5f) - 1;
    
    uint32_t psc = 0;
    if (arr > 0xFFFF)
    {
        psc = (arr / 0xFFFF) + 1;
        arr = arr / (psc + 1);
    }
    
    // 5. 停止硬件以安全修改寄存器
    HAL_TIM_Base_Stop(&htim6);
    HAL_DAC_Stop_DMA(&hdac1, DAC_CHANNEL_2); // 必须暂停 DMA 以更新点数长度
    
    __HAL_TIM_SET_PRESCALER(&htim6, psc);
    __HAL_TIM_SET_AUTORELOAD(&htim6, arr);
    
    // 6. 重新开启并挂载最新的动态点数长度 current_points
    HAL_DAC_Start_DMA(&hdac1, DAC_CHANNEL_2, (uint32_t*)sine_wave_buffer, current_points, DAC_ALIGN_12B_R);
    HAL_TIM_Base_Start(&htim6);
}