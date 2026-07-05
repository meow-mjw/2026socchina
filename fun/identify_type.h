#ifndef IDENTIFY_TYPE_H
#define IDENTIFY_TYPE_H

#include <stdint.h>

typedef enum {
    CIRCUIT_UNKNOWN = 0,
    CIRCUIT_1ST_LOW_PASS,   // 一阶低通 (RC/RL)
    CIRCUIT_2ND_LOW_PASS,   // 二阶低通 (RLC)
    CIRCUIT_1ST_HIGH_PASS,  // 一阶高通 (CR/LR)
    CIRCUIT_2ND_HIGH_PASS,  // 二阶高通 (RLC)
	CIRCUIT_BAND_REJECT, 		//带阻
    CIRCUIT_BAND_PASS       // 带通
} CircuitType_t;




CircuitType_t Identify_Circuit_Type(const float *buffer, float log_step);
void Display_Circuit_Result(CircuitType_t type);

#endif

