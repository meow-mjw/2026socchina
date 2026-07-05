#include "identify_type.h"
#include <stdio.h>
#include <string.h>
#include "sweep.h"
#include "tjctrl.h"
#include "usart.h"



CircuitType_t Identify_Circuit_Type(const float *buffer, float log_step)
{
    float max_gain = -100.0f;
    float min_gain = 100.0f;
    int max_idx = 0;
    int min_idx = 0;

    // 1. 同时寻找全局最大值、最小值及其索引
    for (int i = 0; i < SWEEP_POINTS; i++) {
        if (buffer[i] > max_gain) { max_gain = buffer[i]; max_idx = i; }
        if (buffer[i] < min_gain) { min_gain = buffer[i]; min_idx = i; }
    }

    // 全程波动太小，无法判断
    if ((max_gain - min_gain) < 4.0f) {
        return CIRCUIT_UNKNOWN; 
    }

    // 计算两端平滑后的增益
    float start_gain = (buffer[0] + buffer[1] + buffer[2]) / 3.0f;
    float end_gain = (buffer[SWEEP_POINTS-1] + buffer[SWEEP_POINTS-2] + buffer[SWEEP_POINTS-3]) / 3.0f;

    // 2. 判据一：带通 (中间高，两头低)
    if (max_idx > (SWEEP_POINTS * 0.1f) && max_idx < (SWEEP_POINTS * 0.9f)) {
        if ((max_gain - start_gain) > 5.0f && (max_gain - end_gain) > 5.0f) {
            return CIRCUIT_BAND_PASS;
        }
    }

    // 3. 【新增】判据二：带阻 (中间低，两头高)
    // 凹坑（最小值）既不在开头也不在结尾，且两端相对凹坑都高出 5dB 以上
    if (min_idx > (SWEEP_POINTS * 0.1f) && min_idx < (SWEEP_POINTS * 0.9f)) {
        if ((start_gain - min_gain) > 5.0f && (end_gain - min_gain) > 5.0f) {
            return CIRCUIT_BAND_REJECT;
        }
    }

    // 4. 判据三：低通系列 (低频高，高频低)
    if (start_gain > (end_gain + 5.0f)) {
        int p1 = max_idx + 10;
        int p2 = max_idx + 60;
        if (p2 >= SWEEP_POINTS) p2 = SWEEP_POINTS - 1;
        if (p1 >= p2) { p1 = max_idx; p2 = SWEEP_POINTS - 1; }

        float delta_dB = buffer[p2] - buffer[p1];
        float delta_log_f = (p2 - p1) * log_step;
        float slope = delta_dB / delta_log_f;

        if (end_gain < -35.0f) return CIRCUIT_2ND_LOW_PASS;
        else                return CIRCUIT_1ST_LOW_PASS;
    }

    // 5. 判据四：高通系列 (低频低，高频高)
    if (end_gain > (start_gain + 5.0f)) {
        int p1 = 0;
        int p2 = max_idx;
        if (p2 - p1 < 15) p2 = 15;

        float delta_dB = buffer[p2] - buffer[p1];
        float delta_log_f = (p2 - p1) * log_step;
        float slope = delta_dB / delta_log_f; 

        if (slope > 13.0f)  return CIRCUIT_2ND_HIGH_PASS;
        else                return CIRCUIT_1ST_HIGH_PASS;
    }

    return CIRCUIT_UNKNOWN;
}




/**
  * @brief  将电路识别结果同步显示到串口屏上
  * @param  type 识别出的电路类型枚举
  */
void Display_Circuit_Result(CircuitType_t type)
{
    int n5_val;

    
    switch(type)
    {
        case CIRCUIT_1ST_LOW_PASS:   n5_val = 0;break;
        case CIRCUIT_1ST_HIGH_PASS:  n5_val = 1;break;
        case CIRCUIT_2ND_HIGH_PASS:  n5_val = 2;break;
        case CIRCUIT_2ND_LOW_PASS:   n5_val = 3;break;
        case CIRCUIT_BAND_PASS:      n5_val = 4;break;
        case CIRCUIT_BAND_REJECT:    n5_val = 5;break; 
        default:                     n5_val = 6;break;
    }

    char cmd_buf[64];

    
    sprintf(cmd_buf, "page1.n5.val=%d", (int)n5_val);
    HAL_UART_Transmit_Str(&huart1, cmd_buf);
}

