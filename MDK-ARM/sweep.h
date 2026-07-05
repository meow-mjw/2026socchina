#ifndef SWEEP_H
#define SWEEP_H

#include <stdint.h>
/* 扫频参数 */
#define SWEEP_START_FREQ   1.0f      // 起始频率 
#define SWEEP_END_FREQ     100.0f  // 终止频率 
#define SWEEP_POINTS       447  // 与屏幕点数一致
#define gain 1.0f  //输入端放大倍数

void SweepAndDisplay(void);   // 执行一次扫频并显示


void Display_ClearWave(void);
#endif