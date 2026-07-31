#include "encoder.h"
#include "main.h"
#include "stm32f3xx_hal.h"

// Pins (from CubeMX defines)
#define ENC_CLK_PIN ENC_CLK_Pin
#define ENC_DT_PIN  ENC_DT_Pin
#define ENC_SW_PIN  ENC_SW_Pin
#define ENC_PORT    ENC_CLK_GPIO_Port

static volatile int8_t accumulator = 0;
static volatile int8_t delta_ready = 0;
static volatile uint8_t btn_pressed_flag = 0;
static volatile uint8_t btn_long_flag = 0;

static uint8_t last_state = 0;
static uint32_t btn_down_ms = 0;

void Encoder_Init(void) {
    last_state = ((HAL_GPIO_ReadPin(ENC_PORT, ENC_CLK_PIN) == GPIO_PIN_SET) << 1) |
                 (HAL_GPIO_ReadPin(ENC_PORT, ENC_DT_PIN) == GPIO_PIN_SET);
}

// Call from HAL_GPIO_EXTI_Callback
void Encoder_HandleEXTI(uint16_t GPIO_Pin) {
    if (GPIO_Pin == ENC_CLK_PIN || GPIO_Pin == ENC_DT_PIN) {
        uint8_t cur = ((HAL_GPIO_ReadPin(ENC_PORT, ENC_CLK_PIN) == GPIO_PIN_SET) << 1) |
                      (HAL_GPIO_ReadPin(ENC_PORT, ENC_DT_PIN) == GPIO_PIN_SET);
        static const int8_t table[16] = {0,-1,1,0,1,0,0,-1,-1,0,0,1,0,1,-1,0};
        int idx = (last_state << 2) | cur;
        int8_t mv = table[idx & 0x0F];
        last_state = cur;
        if (mv != 0) {
            accumulator += mv;
            if (accumulator >= 4) { accumulator = 0; delta_ready = 1; accumulator = 0; /* cw */ }
            if (accumulator <= -4) { accumulator = 0; delta_ready = -1; accumulator = 0; /* ccw */ }
        }
    } else if (GPIO_Pin == ENC_SW_PIN) {
        // button pressed (falling edge)
        btn_pressed_flag = 1;
        btn_down_ms = HAL_GetTick();
    }
    // long-press detection handled in Systick or consumed by caller
}

int8_t Encoder_ConsumeDelta(void) {
    if (delta_ready == 0) return 0;
    int8_t v = delta_ready;
    delta_ready = 0;
    return v;
}

uint8_t Encoder_ConsumeButton(void) {
    if (btn_pressed_flag) {
        btn_pressed_flag = 0;
        return 1;
    }
    return 0;
}

uint8_t Encoder_ConsumeLongPress(void) {
    if (btn_long_flag) {
        btn_long_flag = 0;
        return 1;
    }
    return 0;
}
