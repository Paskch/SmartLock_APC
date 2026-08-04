/*
 * ldr.c — Light Dependent Resistor module (MOCKED)
 *
 * Hardware: PA1 / ADC1_IN2 with voltage divider (3.3 V → LDR → PA1 → 10 kΩ → GND)
 *
 * Currently the 10 kΩ resistor is not connected, so all ADC readings are
 * mocked to return 0 (dark).  Tamper detection is simulated via the USER
 * button (PA0) instead.
 *
 * To enable real ADC readings:
 *   1. Connect the voltage divider on PA1
 *   2. Uncomment the ADC code sections below
 *   3. Call HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED) in LDR_Init
 */

#include "ldr.h"
#include "main.h"

extern ADC_HandleTypeDef hadc1;

void LDR_Init(void)
{
    /* Uncomment when physical LDR is connected:
     * HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED);
     */
}

uint16_t LDR_Read(void)
{
    /* Uncomment when physical LDR is connected:
    HAL_ADC_Start(&hadc1);
    if (HAL_ADC_PollForConversion(&hadc1, 50) == HAL_OK) {
        uint16_t val = (uint16_t)HAL_ADC_GetValue(&hadc1);
        HAL_ADC_Stop(&hadc1);
        return val;
    }
    HAL_ADC_Stop(&hadc1);
    */
    return 0;  /* mock: always dark */
}

uint16_t LDR_Calibrate(void)
{
    /* Uncomment when physical LDR is connected:
    uint32_t sum = 0;
    for (int i = 0; i < 16; i++) {
        sum += LDR_Read();
        HAL_Delay(5);
    }
    return (uint16_t)(sum / 16);
    */
    return 0;  /* mock */
}
