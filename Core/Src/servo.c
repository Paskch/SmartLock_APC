/*
 * servo.c — Gestione di servo posizionale oppure a rotazione continua.
 *
 * Il profilo viene selezionato in app_config.h commentando/decommentando
 * SMART_LOCK_PROFILE_DANIELE oppure SMART_LOCK_PROFILE_PASQUALE.
 *
 * TIM4_CH1 e' configurato con risoluzione di 1 us e periodo di 20 ms.
 */

#include "servo.h"
#include "app_config.h"
#include "main.h"

extern TIM_HandleTypeDef htim4;

static uint8_t servo_busy = 0U;
static uint8_t servo_open = 0U;
static uint8_t target_open = 0U;
static uint32_t movement_end_ms = 0U;

static uint8_t deadline_reached(uint32_t now, uint32_t deadline)
{
    return ((int32_t)(now - deadline) >= 0) ? 1U : 0U;
}

void Servo_Init(void)
{
    HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);

#if APP_SERVO_CONTINUOUS_ROTATION
    Servo_SetUs(APP_SERVO_CONT_STOP_US);
    servo_busy = 0U;
    servo_open = 0U;
    target_open = 0U;
#else
    Servo_SetUs(APP_SERVO_POS_CLOSED_US);
    servo_busy = 0U;
    servo_open = 0U;
    target_open = 0U;
#endif
}

void Servo_SetUs(uint16_t pulse_us)
{
    if (pulse_us < 500U)
    {
        pulse_us = 500U;
    }

    if (pulse_us > 2500U)
    {
        pulse_us = 2500U;
    }

    __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, pulse_us);
}

void Servo_Open(void)
{
    target_open = 1U;
    servo_busy = 1U;

#if APP_SERVO_CONTINUOUS_ROTATION
    /* Servo continuo: 1100 us = rotazione di apertura. */
    Servo_SetUs(APP_SERVO_CONT_OPEN_US);
    movement_end_ms = HAL_GetTick() + APP_SERVO_CONT_OPEN_TIME_MS;
#else
    /* Servo posizionale: 2000 us = posizione aperta. */
    Servo_SetUs(APP_SERVO_POS_OPEN_US);
    movement_end_ms = HAL_GetTick() + APP_SERVO_POS_SETTLE_TIME_MS;
#endif
}

void Servo_Close(void)
{
    target_open = 0U;
    servo_busy = 1U;

#if APP_SERVO_CONTINUOUS_ROTATION
    /* Servo continuo: 1900 us = rotazione di chiusura. */
    Servo_SetUs(APP_SERVO_CONT_CLOSE_US);
    movement_end_ms = HAL_GetTick() + APP_SERVO_CONT_CLOSE_TIME_MS;
#else
    /* Servo posizionale: 1000 us = posizione chiusa. */
    Servo_SetUs(APP_SERVO_POS_CLOSED_US);
    movement_end_ms = HAL_GetTick() + APP_SERVO_POS_SETTLE_TIME_MS;
#endif
}

void Servo_Stop(void)
{
#if APP_SERVO_CONTINUOUS_ROTATION
    /* Il servo continuo deve essere riportato al comando di arresto. */
    Servo_SetUs(APP_SERVO_CONT_STOP_US);
#endif

    servo_busy = 0U;
    servo_open = target_open;
}

void Servo_Process(void)
{
    if (servo_busy && deadline_reached(HAL_GetTick(), movement_end_ms))
    {
        Servo_Stop();
    }
}

uint8_t Servo_IsBusy(void)
{
    return servo_busy;
}

uint8_t Servo_IsOpen(void)
{
    return servo_open;
}
