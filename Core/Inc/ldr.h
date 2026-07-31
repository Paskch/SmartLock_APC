#ifndef LDR_H
#define LDR_H
#include <stdint.h>

void LDR_Init(void);
uint16_t LDR_Calibrate(void);
uint16_t LDR_GetLast(void);
void LDR_StartConversion_IT(void);
void LDR_ADC_Callback(uint32_t value);
uint8_t TamperDetected(uint16_t baseline, uint16_t threshold);

#endif
