/*
 * smart_lock.c — Finite State Machine for the digital lock
 *
 * States: INIT → LOCKED ↔ PIN_ENTRY → UNLOCKED
 *                            ↓
 *                        WRONG_PIN → LOCKOUT
 *         LOCKED → ALARM (via USER button mock)
 *
 * All timing is non-blocking (HAL_GetTick based).
 */

#include "smart_lock.h"
#include "servo.h"
#include "encoder.h"
#include "outputs.h"
#include "ui.h"
#include "ldr.h"
#include "main.h"
#include <string.h>

/* ---------- Configuration ---------- */
#define PIN_LENGTH      4
#define MAX_ATTEMPTS    3
#define LOCKOUT_MS      10000   /* 10 seconds */
#define UNLOCK_MS       5000    /* 5 seconds  */
#define WRONG_PIN_MS    1500    /* show error 1.5 s */
#define LED_BLINK_MS    250     /* blink period */

/* ---------- Internal state ---------- */
static const uint8_t correct_pin[PIN_LENGTH] = {1, 2, 3, 4};
static uint8_t  entered_pin[PIN_LENGTH];
static uint8_t  pin_index     = 0;
static uint8_t  current_digit = 0;
static uint8_t  attempts      = 0;

static LockState state           = STATE_INIT;
static uint32_t  state_enter_ms  = 0;
static uint32_t  timed_until_ms  = 0;

static uint32_t  last_blink_ms   = 0;
static uint8_t   last_countdown  = 0xFF;

/* Flag set by EXTI callback, consumed in Process */
static volatile uint8_t user_btn_pending = 0;

/* ---------- Internal helpers ---------- */

static void reset_pin(void)
{
    memset(entered_pin, 0, sizeof(entered_pin));
    pin_index     = 0;
    current_digit = 0;
}

static uint8_t check_pin(void)
{
    for (uint8_t i = 0; i < PIN_LENGTH; i++) {
        if (entered_pin[i] != correct_pin[i]) return 0;
    }
    return 1;
}

static void change_state(LockState ns)
{
    state          = ns;
    state_enter_ms = HAL_GetTick();
    last_countdown = 0xFF;

    switch (ns)
    {
    case STATE_INIT:
        break;

    case STATE_LOCKED:
        reset_pin();
        LEDs_AllOff();
        LEDs_SetLocked();
        Servo_Close();
        Buzzer_Off();
        UI_ShowLocked();
        break;

    case STATE_PIN_ENTRY:
        reset_pin();
        UI_ShowPinEntry(entered_pin, pin_index, current_digit, attempts);
        break;

    case STATE_WRONG_PIN:
        timed_until_ms = HAL_GetTick() + WRONG_PIN_MS;
        LEDs_AllOff();
        Buzzer_Beep(200);
        UI_ShowWrongPin();
        break;

    case STATE_LOCKOUT:
        timed_until_ms = HAL_GetTick() + LOCKOUT_MS;
        LEDs_AllOff();
        UI_ShowLockout((uint8_t)(LOCKOUT_MS / 1000));
        break;

    case STATE_UNLOCKED:
        timed_until_ms = HAL_GetTick() + UNLOCK_MS;
        Servo_Open();
        LEDs_AllOff();
        LEDs_SetUnlocked();
        UI_ShowUnlocked((uint8_t)(UNLOCK_MS / 1000));
        break;

    case STATE_ALARM:
        LEDs_AllOff();
        Buzzer_On();
        UI_ShowAlarm();
        break;
    }
}

/* ---------- Public API ---------- */

void SmartLock_Init(void)
{
    Servo_Init();
    Outputs_Init();
    UI_Init();
    Encoder_Init();
    LDR_Init();
    change_state(STATE_LOCKED);
}

void SmartLock_Process(void)
{
    uint32_t now = HAL_GetTick();

    /* --- Consume encoder events --- */
    int8_t  step = Encoder_GetStep();
    uint8_t btn  = Encoder_GetButton();

    /* --- Encoder rotation (only in PIN_ENTRY) --- */
    if (step != 0 && state == STATE_PIN_ENTRY)
    {
        int8_t new_d = (int8_t)current_digit + step;
        /* wrap 0–9 */
        current_digit = (uint8_t)(((new_d % 10) + 10) % 10);
        entered_pin[pin_index] = current_digit;
        UI_ShowPinEntry(entered_pin, pin_index, current_digit, attempts);
    }

    /* --- Encoder button --- */
    if (btn)
    {
        switch (state)
        {
        case STATE_LOCKED:
            change_state(STATE_PIN_ENTRY);
            break;

        case STATE_PIN_ENTRY:
            entered_pin[pin_index] = current_digit;
            pin_index++;
            current_digit = 0;
            if (pin_index >= PIN_LENGTH)
            {
                if (check_pin()) {
                    attempts = 0;
                    change_state(STATE_UNLOCKED);
                } else {
                    attempts++;
                    change_state(STATE_WRONG_PIN);
                }
            }
            else
            {
                UI_ShowPinEntry(entered_pin, pin_index, current_digit, attempts);
            }
            break;

        case STATE_UNLOCKED:
            /* Immediate re-lock on encoder press */
            change_state(STATE_LOCKED);
            break;

        default:
            break;
        }
    }

    /* --- User button (tamper mock) --- */
    if (user_btn_pending)
    {
        user_btn_pending = 0;
        if (state == STATE_LOCKED || state == STATE_PIN_ENTRY) {
            change_state(STATE_ALARM);
        } else if (state == STATE_ALARM) {
            change_state(STATE_LOCKED);
        }
    }

    /* --- Timed transitions --- */
    if (state == STATE_WRONG_PIN && now >= timed_until_ms)
    {
        if (attempts >= MAX_ATTEMPTS)
            change_state(STATE_LOCKOUT);
        else
            change_state(STATE_LOCKED);
    }

    if (state == STATE_LOCKOUT && now >= timed_until_ms)
    {
        attempts = 0;
        change_state(STATE_LOCKED);
    }

    if (state == STATE_UNLOCKED && now >= timed_until_ms)
    {
        change_state(STATE_LOCKED);
    }

    /* --- Periodic updates (countdown displays, LED blinking) --- */
    if (state == STATE_LOCKOUT)
    {
        uint8_t rem = (now < timed_until_ms)
                      ? (uint8_t)((timed_until_ms - now) / 1000) + 1 : 0;
        if (rem != last_countdown) {
            last_countdown = rem;
            UI_ShowLockout(rem);
        }
        if ((now - last_blink_ms) >= LED_BLINK_MS) {
            last_blink_ms = now;
            LEDs_SetError();
        }
    }

    if (state == STATE_UNLOCKED)
    {
        uint8_t rem = (now < timed_until_ms)
                      ? (uint8_t)((timed_until_ms - now) / 1000) + 1 : 0;
        if (rem != last_countdown) {
            last_countdown = rem;
            UI_ShowUnlocked(rem);
        }
    }

    if (state == STATE_WRONG_PIN)
    {
        if ((now - last_blink_ms) >= LED_BLINK_MS) {
            last_blink_ms = now;
            LEDs_SetError();
        }
    }

    if (state == STATE_ALARM)
    {
        if ((now - last_blink_ms) >= LED_BLINK_MS) {
            last_blink_ms = now;
            LEDs_SetAlarm();
        }
    }

    /* --- Non-blocking buzzer management --- */
    Outputs_Process();
}

/*
 * Called from EXTI0 callback (USER button PA0).
 * Sets a flag consumed by SmartLock_Process in the main loop.
 */
void SmartLock_OnUserButton(void)
{
    user_btn_pending = 1;
}
