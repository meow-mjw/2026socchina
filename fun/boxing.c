#include "boxing.h"
#include "tjctrl.h"
#include "usart.h"


/**
 * @brief  将电压原始值直接发给屏幕绘制
 * @note   
 */
void Display_AddwavePoint(uint32_t val)
{
    char tx_buffer[32]; 
    
    // 1. 转换 Y 坐标
    uint16_t y = val_to_y(val);
    
    // 2. 格式化 add 指令 (直接发送这一个点)
    sprintf(tx_buffer, "add s0.id,0,%u", y);
    
    // 3. 发送到串口屏
    HAL_UART_Transmit_Str(&huart1, tx_buffer);
}



uint16_t val_to_y(uint16_t val)
{
   

    // 将 0 映射到底部(0)，65535 映射到顶部(DISPLAY_MAX_SCALE-1)
    float y_float = ((float)val / 65535.0f) *(DISPLAY_MAX_SCALE - 1);
    uint16_t y = (uint16_t)(y_float + 0.5f);  // 四舍五入

    // 边界保护
    if (y >= DISPLAY_MAX_SCALE) y = DISPLAY_MAX_SCALE - 1;
    return y;
}



/**
 * @brief  将电压原始值直接发给屏幕绘制
 * @note   
 */
void Display_Add_dBPoint(float val)
{
    char tx_buffer[32]; 
    
    // 1. 转换 Y 坐标
    uint16_t y = gain_to_y(val);
    
    // 2. 格式化 add 指令 (直接发送这一个点)
    sprintf(tx_buffer, "add s1.id,0,%u", y);
    
    // 3. 发送到串口屏
    HAL_UART_Transmit_Str(&huart1, tx_buffer);
}



/**
  * @brief  增益值转换为屏幕Y坐标
  * @param  gain_dB  增益（-40 ~ 0）
  * @retval 
  */
uint16_t gain_to_y(float gain_dB)
{
    // 1. 严格限制输入范围在 -40dB 到 0dB 之间
    if (gain_dB > 0.0f)   gain_dB = 0.0f;
    if (gain_dB < -40.0f) gain_dB = -40.0f;

    // 2. 映射计算：
    
    float y_float = ((40+gain_dB) / 40.0f) * 202.0f;
    
    // 3. 四舍五入
    uint16_t y = (uint16_t)(y_float + 0.5f);  

    // 4. 强行边界截断，防止浮点计算因极小误差溢出范围
    if (y < 0)  y = 0;
    if (y > 202) y = 202;

    return y;
}



