#include "outputs.h"
#include "main.h"

#define LED_PORT GPIOE
static const uint16_t LED_PINS[8] = {GPIO_PIN_8, GPIO_PIN_9, GPIO_PIN_10, GPIO_PIN_11, GPIO_PIN_12, GPIO_PIN_13, GPIO_PIN_14, GPIO_PIN_15};
#define BUZZER_PORT GPIOB
#define BUZZER_PIN GPIO_PIN_0

void Outputs_Init(void) {
    Outputs_AllOff();
}

void Outputs_AllOff(void) {
    for (int i=0;i<8;i++) HAL_GPIO_WritePin(LED_PORT, LED_PINS[i], GPIO_PIN_RESET);
    HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
}

void LEDs_SetLocked(void) {
    Outputs_AllOff();
    HAL_GPIO_WritePin(LED_PORT, LED_PINS[0], GPIO_PIN_SET); // example: red
}
void LEDs_SetUnlocked(void) {
    Outputs_AllOff();
    HAL_GPIO_WritePin(LED_PORT, LED_PINS[7], GPIO_PIN_SET); // example: green
}
void LEDs_SetError(void) {
    // toggle a red LED - non-blocking toggle done by caller
    HAL_GPIO_TogglePin(LED_PORT, LED_PINS[0]);
}
void LEDs_SetAlarm(void) {
    HAL_GPIO_TogglePin(LED_PORT, LED_PINS[0]);
    HAL_GPIO_TogglePin(LED_PORT, LED_PINS[1]);
}

void Buzzer_On(void) { HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_SET); }
void Buzzer_Off(void) { HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET); }
void Buzzer_Beep(uint32_t ms) {
    Buzzer_On();
    HAL_Delay(ms);
    Buzzer_Off();
}
