/*
 * outputs.c — LED and buzzer control
 *
 * LEDs on STM32F3 Discovery (PE8..PE15):
 *   PE8  = LD4 (blue)     PE12 = LD9  (blue)
 *   PE9  = LD3 (red)      PE13 = LD10 (red)
 *   PE10 = LD5 (orange)   PE14 = LD8  (orange)
 *   PE11 = LD7 (green)    PE15 = LD6  (green)
 *
 * Buzzer: PB0, active HIGH
 */

#include "outputs.h"
#include "main.h"

#define LED_PORT    GPIOE
#define LED_ALL     (GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11 | \
                     GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15)
#define LED_BLUE    (GPIO_PIN_8  | GPIO_PIN_12)
#define LED_RED     (GPIO_PIN_9  | GPIO_PIN_13)
#define LED_ORANGE  (GPIO_PIN_10 | GPIO_PIN_14)
#define LED_GREEN   (GPIO_PIN_11 | GPIO_PIN_15)

#define BUZZER_PORT GPIOB
#define BUZZER_PIN  GPIO_PIN_0

/* Non-blocking buzzer auto-off timestamp (0 = inactive) */
static uint32_t buzzer_off_at = 0;

/*
 * Tone generation flag.  When non-zero, SysTick toggles PB0 every tick
 * producing a ~500 Hz square wave (1 ms HIGH + 1 ms LOW = 2 ms period).
 */
static volatile uint8_t buzzer_tone = 0;

/* ------------------------------------------------------------------ */

void Outputs_Init(void)
{
    Outputs_AllOff();
}

void Outputs_AllOff(void)
{
    HAL_GPIO_WritePin(LED_PORT, LED_ALL, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
    buzzer_off_at = 0;
    buzzer_tone   = 0;
}

/* Call from main loop to handle non-blocking buzzer timeout */
void Outputs_Process(void)
{
    if (buzzer_off_at != 0 && HAL_GetTick() >= buzzer_off_at) {
        buzzer_tone   = 0;
        buzzer_off_at = 0;
        HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
    }
}

/* Call from SysTick_Handler every 1 ms — generates audible tone */
void Outputs_SysTick(void)
{
    if (buzzer_tone) {
        HAL_GPIO_TogglePin(BUZZER_PORT, BUZZER_PIN);
    }
}

/* ---- LED patterns ---- */

void LEDs_AllOff(void)
{
    HAL_GPIO_WritePin(LED_PORT, LED_ALL, GPIO_PIN_RESET);
}

void LEDs_SetLocked(void)
{
    LEDs_AllOff();
    HAL_GPIO_WritePin(LED_PORT, LED_BLUE, GPIO_PIN_SET);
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

/* ---- Buzzer ---- */

void Buzzer_On(void)
{
    buzzer_tone   = 1;     /* SysTick will toggle PB0 → ~500 Hz tone */
    buzzer_off_at = 0;     /* no auto-off */
}

void Buzzer_Off(void)
{
    buzzer_tone = 0;
    HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
    buzzer_off_at = 0;
}

/* Non-blocking beep: tone for ms milliseconds, then auto-off */
void Buzzer_Beep(uint32_t ms)
{
    buzzer_tone   = 1;
    buzzer_off_at = HAL_GetTick() + ms;
}
