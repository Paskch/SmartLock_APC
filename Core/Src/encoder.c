/*
 * encoder.c — Driver dell'encoder rotativo.
 *
 * CLK = PC1: campionato ogni 1 ms dal SysTick.
 * DT  = PC2: campionato ogni 1 ms dal SysTick.
 * SW  = PC3: interrupt EXTI sul fronte di discesa con debounce.
 */

#include "encoder.h"
#include "main.h"

static const int8_t enc_table[16] =
{
     0, -1,  1,  0,
     1,  0,  0, -1,
    -1,  0,  0,  1,
     0,  1, -1,  0
};

static uint8_t enc_last = 0U;
static int8_t enc_accum = 0;
static volatile int8_t enc_step = 0;
static volatile uint8_t enc_btn = 0U;
static uint32_t enc_btn_ms = 0U;

void Encoder_Init(void)
{
    enc_last = (uint8_t)(
        ((HAL_GPIO_ReadPin(ENC_CLK_GPIO_Port, ENC_CLK_Pin) == GPIO_PIN_SET) << 1) |
         (HAL_GPIO_ReadPin(ENC_DT_GPIO_Port, ENC_DT_Pin) == GPIO_PIN_SET)
    );

    enc_accum = 0;
    Encoder_ClearEvents();
}

void Encoder_Poll(void)
{
    uint8_t current_state;
    int8_t movement;

    current_state = (uint8_t)(
        ((HAL_GPIO_ReadPin(ENC_CLK_GPIO_Port, ENC_CLK_Pin) == GPIO_PIN_SET) << 1) |
         (HAL_GPIO_ReadPin(ENC_DT_GPIO_Port, ENC_DT_Pin) == GPIO_PIN_SET)
    );

    movement = enc_table[(enc_last << 2) | current_state];
    enc_last = current_state;
    enc_accum += movement;

    if (enc_accum >= 4)
    {
        enc_accum = 0;
        if (enc_step < 127)
        {
            enc_step++;
        }
    }
    else if (enc_accum <= -4)
    {
        enc_accum = 0;
        if (enc_step > -128)
        {
            enc_step--;
        }
    }
}

void Encoder_SW_EXTI(void)
{
    uint32_t now = HAL_GetTick();

    if ((now - enc_btn_ms) > 200U)
    {
        enc_btn_ms = now;
        enc_btn = 1U;
    }
}

int8_t Encoder_GetStep(void)
{
    int8_t step;
    uint32_t interrupt_state;

    interrupt_state = __get_PRIMASK();
    __disable_irq();

    step = enc_step;
    enc_step = 0;

    if (interrupt_state == 0U)
    {
        __enable_irq();
    }

    return step;
}

uint8_t Encoder_GetButton(void)
{
    uint8_t button;
    uint32_t interrupt_state;

    interrupt_state = __get_PRIMASK();
    __disable_irq();

    button = enc_btn;
    enc_btn = 0U;

    if (interrupt_state == 0U)
    {
        __enable_irq();
    }

    return button;
}

void Encoder_ClearEvents(void)
{
    uint32_t interrupt_state;

    interrupt_state = __get_PRIMASK();
    __disable_irq();

    enc_step = 0;
    enc_btn = 0U;

    if (interrupt_state == 0U)
    {
        __enable_irq();
    }
}
