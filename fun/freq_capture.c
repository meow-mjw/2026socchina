#include "tim.h"  // 包含定时器句柄
#include "freq_capture.h"
#include "math.h"

// 局部静态变量，避免污染全局命名空间
static uint32_t IC_Val1 = 0;
static uint32_t IC_Val2 = 0;
static uint32_t Difference = 0;
static uint8_t Is_First_Captured = 0;

// 【新增】：用于记录经过的周期数
static uint32_t Cycle_Count = 0; 

// 对外提供的频率结果
float Signal_Frequency = 0.0f; 
float rounded_freq = 0.0f;

#define TIMER_CLOCK_FREQ 240000000.0f 

// 【核心参数】：测量跨度。数字越大越精准，但响应越慢。
#define MEASURE_CYCLES 64 

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    // 1. 检查是否是 TIM5 的通道 2
    if (htim->Instance == TIM5 && htim->Channel == HAL_TIM_ACTIVE_CHANNEL_2) 
    {
        if (Is_First_Captured == 0) 
        {
            // 捕获第一个起始边沿
            IC_Val1 = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2);
            Is_First_Captured = 1;  
            Cycle_Count = 0; // 重置周期计数器
        }
        else if (Is_First_Captured == 1) 
        {
            // 每次触发中断，说明经过了 1 个周期
            Cycle_Count++; 
            
            // 只有当积累到设定的周期数（64个）时，才进行计算
            if (Cycle_Count >= MEASURE_CYCLES) 
            {
                IC_Val2 = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2); 
                
                // 2. TIM5 是 32位，直接减法即可，依赖无符号数溢出特性自动处理回绕
                Difference = IC_Val2 - IC_Val1;
                
                if (Difference != 0)
                {
                    // 【核心修改】：计算公式改变。总时间(Difference)对应的是 64 个周期
                    // 频率 = (定时器频率 * 周期数) / 总计数值
                    Signal_Frequency = (TIMER_CLOCK_FREQ * MEASURE_CYCLES) / (float)Difference;
                    rounded_freq = roundf(Signal_Frequency);
                }
                
                // 3. 计算完毕，重置状态，准备下一次 64 周期的测量
                Is_First_Captured = 0; 
                
                /* * 进阶优化方案（可选）：
                 * 如果你想让测量完全连续（不漏掉中间的1个边沿），
                 * 可以删掉上面的 Is_First_Captured = 0; 
                 * 改为使用以下两行：
                 * IC_Val1 = IC_Val2; // 把当前的结束点作为下一轮的起点
                 * Cycle_Count = 0;   // 重新计数
                 */
            }
        }
    }
}

// 提供一个启动函数给主程序调用
void Freq_Measure_Init(void)
{
    HAL_TIM_IC_Start_IT(&htim5, TIM_CHANNEL_2); 
}