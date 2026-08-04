/*
 * servo.c — SG90 servo control via TIM4_CH1 PWM on PD12
 *
 * Timer configured for 1 µs tick resolution:
 *   SYSCLK = 48 MHz, TIM4 on APB1 (×2) = 48 MHz
 *   Prescaler = 47  →  1 MHz  →  1 µs/tick
 *   Period = 19999  →  20 ms  →  50 Hz
 *
 * CCR value directly equals pulse width in microseconds:
 *   1000 µs → closed position
 *   2000 µs → open position
 */

#include "servo.h"
#include "main.h"

extern TIM_HandleTypeDef htim4;

#define SERVO_US_CLOSED  1000
#define SERVO_US_OPEN    2000

void Servo_Init(void)
{
    HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);
    Servo_Close();
}

void Servo_SetUs(uint16_t pulse_us)
{
    if (pulse_us < 500)  pulse_us = 500;
    if (pulse_us > 2500) pulse_us = 2500;
    __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, pulse_us);
}

void Servo_Open(void)  { Servo_SetUs(SERVO_US_OPEN);   }
void Servo_Close(void) { Servo_SetUs(SERVO_US_CLOSED); }
