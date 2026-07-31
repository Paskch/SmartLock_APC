#include "ldr.h"
#include "main.h"
#include <stdint.h>

extern ADC_HandleTypeDef hadc1;

static volatile uint16_t ldr_last_value = 0;

void LDR_Init(void) {
    // ADC init done in CubeMX
}

uint16_t LDR_Calibrate(void) {
    const int samples = 16;
    uint32_t sum = 0;
    for (int i = 0; i < samples; ++i) {
        HAL_ADC_Start(&hadc1);
        if (HAL_ADC_PollForConversion(&hadc1, 50) == HAL_OK) {
            sum += HAL_ADC_GetValue(&hadc1);
        }
        HAL_ADC_Stop(&hadc1);
        HAL_Delay(20);
    }
    ldr_last_value = (uint16_t)(sum / samples);
    return ldr_last_value;
}

uint16_t LDR_GetLast(void) {
    return ldr_last_value;
}

void LDR_StartConversion_IT(void) {
    HAL_ADC_Start_IT(&hadc1);
}

void LDR_ADC_Callback(uint32_t value) {
    ldr_last_value = (uint16_t)value;
}

uint8_t TamperDetected(uint16_t baseline, uint16_t threshold) {
    uint16_t v = LDR_GetLast();
    if (v > baseline + threshold) return 1;
    if (v + threshold < baseline) return 1;
    return 0;
}
