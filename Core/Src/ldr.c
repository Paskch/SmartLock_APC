/*
 * ldr.c — Gestione fotoresistore su PA1 / ADC1_IN2.
 *
 * Il comportamento dipende dal profilo selezionato in app_config.h:
 *
 * SMART_LOCK_PROFILE_DANIELE
 *     Usa realmente ADC1 e il partitore del fotoresistore.
 *
 * SMART_LOCK_PROFILE_PASQUALE
 *     Restituisce sempre buio; la manomissione viene simulata con USER.
 */

#include "ldr.h"
#include "app_config.h"
#include "main.h"

extern ADC_HandleTypeDef hadc1;

void LDR_Init(void)
{
#if APP_USE_REAL_LDR
    if (HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED) != HAL_OK)
    {
        Error_Handler();
    }
#endif
}

uint16_t LDR_Read(void)
{
#if APP_USE_REAL_LDR
    uint16_t value = 0U;

    HAL_ADC_Start(&hadc1);

    if (HAL_ADC_PollForConversion(&hadc1, 10U) == HAL_OK)
    {
        value = (uint16_t)HAL_ADC_GetValue(&hadc1);
    }

    HAL_ADC_Stop(&hadc1);
    return value;
#else
    /* Profilo di test senza partitore LDR: ambiente sempre considerato buio. */
    return 0U;
#endif
}

uint16_t LDR_Calibrate(void)
{
#if APP_USE_REAL_LDR
    uint32_t sum = 0U;
    uint8_t i;

    for (i = 0U; i < 16U; i++)
    {
        sum += LDR_Read();
        HAL_Delay(5U);
    }

    return (uint16_t)(sum / 16U);
#else
    return 0U;
#endif
}
