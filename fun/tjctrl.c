#include "tjctrl.h"
#include <stdlib.h> // 必须包含：为了使用 atof
#include <string.h> // 必须包含：为了使用 strlen
#include "wavegen.h"

/* * 定义解析状态 (仅在本文件内有效)
 */
typedef enum {
    STATE_IDLE = 0,
	STATE_TYPE1,
	STATE_DATA_LOW,   // 新增：读取 data低字节
	STATE_DATA_ME,   // 新增：读取 data中字节
    STATE_DATA_HIGH,  // 新增：读取 data 高字节
    STATE_END1,
    STATE_END2
} RxState_t;

/* * 全局状态变量 (使用 static 修饰，隐藏在当前文件内部，防止外部篡改)
 */
static RxState_t g_state = STATE_IDLE;
volatile uint8_t   g_cmd_type1 = 0;


volatile uint8_t   g_data_middle = 0;
volatile uint8_t   g_data_low = 0;  // 暂存相位的低字节
volatile uint8_t   g_data_high = 0; // 暂存相位的高字节


volatile float  g_data_val = 0;  

volatile uint8_t  flag_rx_complete = 0;
volatile uint8_t  flag_update_amfreq=0;


volatile uint8_t  flag_update_freq = 0;




volatile uint8_t  flag_update_vpp = 0;

volatile float new_vpp_val = 3.3;
volatile float new_freq_val = 1.0;


volatile uint8_t  flag_update_val= 0;
volatile uint16_t new_amp_val = 16895;





/* 内部函数声明 */
//static void TJC_Process_Packet(uint8_t type1);

/**
  * @brief  串口屏协议状态机解析函数
  * @param  byte: 串口收到的单字节数据
  * @retval None
  */
void TJC_UART_Rx_Handler(uint8_t byte) {
    switch (g_state) {
        case STATE_IDLE:
            if (byte == 0xAA) {
                g_state = STATE_TYPE1;
            }
            break;

      
        case STATE_TYPE1:
			g_cmd_type1= byte;
            if (g_cmd_type1 == 0x10||g_cmd_type1 == 0x11) {
                
                g_state = STATE_DATA_LOW;
            } else if (g_cmd_type1 == 0x00||g_cmd_type1 == 0x01 ) {
               
                g_state = STATE_END1;
            } else {
                // 未知指令，重置状态机
                g_state = STATE_IDLE;
            }
            break;
        
		
		case STATE_DATA_LOW:
            g_data_low = byte;
            g_state = STATE_DATA_ME;
            break;
		
		
		case STATE_DATA_ME:
            g_data_middle = byte;
            g_state = STATE_DATA_HIGH;
            break;

        case STATE_DATA_HIGH:
            g_data_high = byte;
            g_state = STATE_END1;
            break;
            
            

        case STATE_END1:
            if (byte == 0x0D) {
                g_state = STATE_END2;
            } else {
                g_state = STATE_IDLE; // 格式错误，重置状态机
            }
            break;

        case STATE_END2:
            if (byte == 0x0A) {
				
				if (g_cmd_type1 == 0x10||g_cmd_type1 == 0x11) {
                    // 1. 定义一个字符数组
                char str_buf[4]; 
                
                // 2. 把收到的3个字节拼成字符串
                str_buf[0] = (char)g_data_low;
                str_buf[1] = (char)g_data_middle;
                str_buf[2] = (char)g_data_high;
                str_buf[3] = '\0'; // 必须加字符串结束符
					
				g_data_val=atof(str_buf);
                }
				
				flag_rx_complete=1;
                // --- 协议解析完成，开始处理数据 ---
               // TJC_Process_Packet(g_cmd_type1);
				
            }
            g_state = STATE_IDLE; // 处理完后回到初始状态，准备接收下一帧
            break;

        default:
            g_state = STATE_IDLE;
            break;
    }
}

/**
  * @brief  执行指令处理
  * @param  type: 
  * @param  
  * @retval None
  */
void TJC_Process_Packet(uint8_t type1) {
    

    switch (type1) {
        case 0x00: 
            //测波形数据
            {
				flag_update_val=1;
				
            }
            break;
			
			
       case 0x01: 
            //测幅频特性曲线
            {
				flag_update_amfreq=1;
				
            }
            break;     
        
       case 0x11:
            //更新vpp
            {
                 
               
                new_vpp_val = g_data_val;
                
                flag_update_vpp = 1; // 置更新标志位，通知主循环
            }
            break;
       case 0x10:
            //更新freq
            {
				
				new_freq_val = g_data_val;
                //new_freq_val = Apply_Vpp_Calibration(g_data_val);
                flag_update_freq = 1; // 置更新标志位，通知主循环
            }
            break;
         
        default:
            break;
		
	}
}

void HAL_UART_Transmit_Str(UART_HandleTypeDef *huart, char *str)
{
    static uint8_t frame_end[3] = {0xFF, 0xFF, 0xFF};
    
    // 发送字符串本身
    HAL_UART_Transmit(huart, (uint8_t*)str, strlen(str), 100);
    // 发送帧尾
    HAL_UART_Transmit(huart, frame_end, 3, 100);
}


