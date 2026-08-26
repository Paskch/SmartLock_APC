/*
 * outputs.c — Gestione LED e buzzer.
 *
 * Il buzzer puo' essere usato in due modi, selezionati in app_config.h:
 *
 * APP_BUZZER_GENERATE_TONE = 0
 *     Buzzer attivo: PB0 alto produce direttamente il suono.
 *
 * APP_BUZZER_GENERATE_TONE = 1
 *     Modulo/buzzer pilotato con onda quadra: SysTick alterna PB0 ogni ms.
 */

#include "outputs.h"
#include "app_config.h"
#include "main.h"

#define LED_PORT    GPIOE
#define LED_ALL     (GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11 | \
                     GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15)
#define LED_RED     (GPIO_PIN_9  | GPIO_PIN_13)
#define LED_ORANGE  (GPIO_PIN_10 | GPIO_PIN_14)
#define LED_GREEN   (GPIO_PIN_11 | GPIO_PIN_15)

#define BUZZER_PORT GPIOB
#define BUZZER_PIN  GPIO_PIN_0

typedef enum
{
    BUZZER_PATTERN_NONE = 0,
    BUZZER_PATTERN_SINGLE,
    BUZZER_PATTERN_DOUBLE_FIRST,
    BUZZER_PATTERN_DOUBLE_PAUSE,
    BUZZER_PATTERN_DOUBLE_SECOND,
    BUZZER_PATTERN_CONTINUOUS
} BuzzerPattern;

static volatile uint8_t buzzer_drive_enabled = 0U;
static BuzzerPattern buzzer_pattern = BUZZER_PATTERN_NONE;
static uint32_t buzzer_deadline_ms = 0U;

static uint8_t deadline_reached(uint32_t now, uint32_t deadline)
{
    return ((int32_t)(now - deadline) >= 0) ? 1U : 0U;
}

static void buzzer_physical_on(void)
{
    buzzer_drive_enabled = 1U;

#if !APP_BUZZER_GENERATE_TONE
    HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_SET);
#endif
}

static void buzzer_physical_off(void)
{
    buzzer_drive_enabled = 0U;
    HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
}

void Outputs_Init(void)
{
    Outputs_AllOff();
}

void Outputs_AllOff(void)
{
    HAL_GPIO_WritePin(LED_PORT, LED_ALL, GPIO_PIN_RESET);
    buzzer_pattern = BUZZER_PATTERN_NONE;
    buzzer_deadline_ms = 0U;
    buzzer_physical_off();
}

void Outputs_Process(void)
{
    uint32_t now = HAL_GetTick();

    switch (buzzer_pattern)
    {
        case BUZZER_PATTERN_SINGLE:
            if (deadline_reached(now, buzzer_deadline_ms))
            {
                buzzer_pattern = BUZZER_PATTERN_NONE;
                buzzer_physical_off();
            }
            break;

        case BUZZER_PATTERN_DOUBLE_FIRST:
            if (deadline_reached(now, buzzer_deadline_ms))
            {
                buzzer_physical_off();
                buzzer_pattern = BUZZER_PATTERN_DOUBLE_PAUSE;
                buzzer_deadline_ms = now + 100U;
            }
            break;

        case BUZZER_PATTERN_DOUBLE_PAUSE:
            if (deadline_reached(now, buzzer_deadline_ms))
            {
                buzzer_physical_on();
                buzzer_pattern = BUZZER_PATTERN_DOUBLE_SECOND;
                buzzer_deadline_ms = now + 100U;
            }
            break;

        case BUZZER_PATTERN_DOUBLE_SECOND:
            if (deadline_reached(now, buzzer_deadline_ms))
            {
                buzzer_physical_off();
                buzzer_pattern = BUZZER_PATTERN_NONE;
            }
            break;

        case BUZZER_PATTERN_CONTINUOUS:
        case BUZZER_PATTERN_NONE:
        default:
            break;
    }
}

void Outputs_SysTick(void)
{
#if APP_BUZZER_GENERATE_TONE
    if (buzzer_drive_enabled)
    {
        /* 1 ms alto + 1 ms basso = onda quadra di circa 500 Hz. */
        HAL_GPIO_TogglePin(BUZZER_PORT, BUZZER_PIN);
    }
#endif
}

void LEDs_AllOff(void)
{
    HAL_GPIO_WritePin(LED_PORT, LED_ALL, GPIO_PIN_RESET);
}

void LEDs_SetLocked(void)
{
    LEDs_AllOff();
    HAL_GPIO_WritePin(LED_PORT, LED_RED, GPIO_PIN_SET);
}

void LEDs_SetUnlocked(void)
{
    LEDs_AllOff();
    HAL_GPIO_WritePin(LED_PORT, LED_GREEN, GPIO_PIN_SET);
}

void LEDs_SetError(void)
{
    HAL_GPIO_TogglePin(LED_PORT, LED_RED);
}

void LEDs_SetAlarm(void)
{
    HAL_GPIO_TogglePin(LED_PORT, LED_RED | LED_ORANGE);
}

void Buzzer_On(void)
{
    buzzer_pattern = BUZZER_PATTERN_CONTINUOUS;
    buzzer_deadline_ms = 0U;
    buzzer_physical_on();
}

void Buzzer_Off(void)
{
    buzzer_pattern = BUZZER_PATTERN_NONE;
    buzzer_deadline_ms = 0U;
    buzzer_physical_off();
}

void Buzzer_Beep(uint32_t ms)
{
    buzzer_pattern = BUZZER_PATTERN_SINGLE;
    buzzer_deadline_ms = HAL_GetTick() + ms;
    buzzer_physical_on();
}

void Buzzer_DoubleBeep(void)
{
    buzzer_pattern = BUZZER_PATTERN_DOUBLE_FIRST;
    buzzer_deadline_ms = HAL_GetTick() + 100U;
    buzzer_physical_on();
}
