/*
 * encoder.c — Rotary encoder driver (polling + EXTI for button)
 *
 * CLK = PC1 (GPIO input, pull-up) — polled every 1 ms from SysTick
 * DT  = PC2 (GPIO input, pull-up) — polled every 1 ms from SysTick
 * SW  = PC3 (EXTI falling edge, pull-up) — interrupt with debounce
 *
 * Uses a 4-entry quadrature state table.  Four valid micro-transitions
 * correspond to one detent step (+1 or -1).
 */

#include "encoder.h"
#include "main.h"

/* Quadrature transition table:  index = (prev<<2)|cur */
static const int8_t enc_table[16] = {
     0, -1,  1,  0,
     1,  0,  0, -1,
    -1,  0,  0,  1,
     0,  1, -1,  0
};

static uint8_t          enc_last   = 0;
static int8_t           enc_accum  = 0;
static volatile int8_t  enc_step   = 0;   /* accumulated detent steps */
static volatile uint8_t enc_btn    = 0;   /* button press flag        */
static uint32_t         enc_btn_ms = 0;   /* last valid press time    */

/* ------------------------------------------------------------------ */

void Encoder_Init(void)
{
    enc_last = (uint8_t)(
        ((HAL_GPIO_ReadPin(ENC_CLK_GPIO_Port, ENC_CLK_Pin) == GPIO_PIN_SET) << 1) |
         (HAL_GPIO_ReadPin(ENC_DT_GPIO_Port,  ENC_DT_Pin)  == GPIO_PIN_SET));
}

/* Called every 1 ms from SysTick_Handler */
void Encoder_Poll(void)
{
    uint8_t cur = (uint8_t)(
        ((HAL_GPIO_ReadPin(ENC_CLK_GPIO_Port, ENC_CLK_Pin) == GPIO_PIN_SET) << 1) |
         (HAL_GPIO_ReadPin(ENC_DT_GPIO_Port,  ENC_DT_Pin)  == GPIO_PIN_SET));

    int8_t mv = enc_table[(enc_last << 2) | cur];
    enc_last = cur;

    enc_accum += mv;
    if (enc_accum >= 4)  { enc_accum = 0; enc_step++; }
    if (enc_accum <= -4) { enc_accum = 0; enc_step--; }
}

/* Called from HAL_GPIO_EXTI_Callback when PC3 falls */
void Encoder_SW_EXTI(void)
{
    uint32_t now = HAL_GetTick();
    if ((now - enc_btn_ms) > 200) {       /* 200 ms debounce */
        enc_btn_ms = now;
        enc_btn    = 1;
    }
}

/* Returns accumulated steps since last call.  Atomic read+clear. */
int8_t Encoder_GetStep(void)
{
    __disable_irq();
    int8_t s = enc_step;
    enc_step  = 0;
    __enable_irq();
    return s;
}

/* Returns 1 if button pressed since last call (consumed). */
uint8_t Encoder_GetButton(void)
{
    if (enc_btn) { enc_btn = 0; return 1; }
    return 0;
}
