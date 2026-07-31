#include "smart_lock.h"
#include "servo.h"
#include "ldr.h"
#include "encoder.h"
#include "outputs.h"
#include "ui.h"
#include "main.h"
#include <string.h>

static uint8_t correct_pin[4] = {1,2,3,4};
static uint8_t entered_pin[4] = {0,0,0,0};
static uint8_t pin_index = 0;
static uint8_t current_digit = 0;
static uint8_t attempts = 0;

static LockState state = STATE_INIT;
static uint32_t state_start_ms = 0;
static uint32_t lockout_until_ms = 0;
static uint32_t unlocked_until_ms = 0;
static uint16_t ldr_baseline = 0;
static uint16_t tamper_threshold = 600;

// flags updated by interrupts
static volatile uint8_t encoder_delta_flag = 0;
static volatile int8_t encoder_delta_val = 0;
static volatile uint8_t encoder_btn_flag = 0;
static volatile uint8_t user_btn_flag = 0;
static volatile uint16_t ldr_last = 0;

static void change_state(LockState new_state);

void SmartLock_Init(void) {
    LDR_Init();
    Encoder_Init();
    Servo_Init();
    Outputs_Init();
    UI_Init();
    HAL_Delay(50);
    ldr_baseline = LDR_Calibrate();
    change_state(STATE_LOCKED);
}

static uint8_t check_pin(void) {
    for (int i=0;i<4;i++) if (entered_pin[i] != correct_pin[i]) return 0;
    return 1;
}

static void reset_pin_entry(void) {
    memset(entered_pin,0,sizeof(entered_pin));
    pin_index = 0;
    current_digit = 0;
}

void SmartLock_Process(void) {
    // process encoder delta event
    if (encoder_delta_flag) {
        encoder_delta_flag = 0;
        int8_t d = encoder_delta_val;
        if (state == STATE_PIN_ENTRY) {
            if (d > 0) current_digit = (current_digit + 1) % 10;
            else if (d < 0) current_digit = (current_digit + 9) % 10;
            entered_pin[pin_index] = current_digit;
            UI_ShowPinEntry(entered_pin, pin_index, attempts, current_digit);
        }
    }

    if (encoder_btn_flag) {
        encoder_btn_flag = 0;
        if (state == STATE_PIN_ENTRY) {
            entered_pin[pin_index] = current_digit;
            pin_index++;
            current_digit = 0;
            if (pin_index >= 4) {
                if (check_pin()) {
                    attempts = 0;
                    change_state(STATE_UNLOCKED);
                } else {
                    attempts++;
                    change_state(STATE_WRONG_PIN);
                    if (attempts >= 3) change_state(STATE_LOCKOUT);
                    else {
                        reset_pin_entry();
                        change_state(STATE_LOCKED);
                    }
                }
            } else {
                UI_ShowPinEntry(entered_pin, pin_index, attempts, current_digit);
            }
        } else if (state == STATE_LOCKED) {
            reset_pin_entry();
            change_state(STATE_PIN_ENTRY);
        }
    }

    if (user_btn_flag) {
        user_btn_flag = 0;
        if (state == STATE_ALARM) {
            // reset alarm
            ldr_baseline = LDR_Calibrate();
            change_state(STATE_LOCKED);
            Buzzer_Off();
        }
    }

    // tamper detection uses last LDR value
    if (state == STATE_LOCKED) {
        if (TamperDetected(ldr_baseline, tamper_threshold)) {
            change_state(STATE_ALARM);
        }
    }

    // timed transitions
    uint32_t now = HAL_GetTick();
    if (state == STATE_UNLOCKED && now > unlocked_until_ms) {
        Servo_Close();
        change_state(STATE_LOCKED);
    }
    if (state == STATE_LOCKOUT && now > lockout_until_ms) {
        attempts = 0;
        change_state(STATE_LOCKED);
    }
}

void SmartLock_EncoderRotate(int8_t delta) {
    encoder_delta_flag = 1;
    encoder_delta_val = delta;
}

void SmartLock_EncoderButton(void) { encoder_btn_flag = 1; }

void SmartLock_UserButton(void) { user_btn_flag = 1; }

void SmartLock_LDR_Update(uint16_t value) { ldr_last = value; }

void SmartLock_ResetAlarm(void) {
    ldr_baseline = LDR_Calibrate();
    change_state(STATE_LOCKED);
    Buzzer_Off();
}

static void change_state(LockState new_state) {
    state = new_state;
    state_start_ms = HAL_GetTick();
    switch(state) {
        case STATE_INIT:
            UI_ShowMessage("INIT...", NULL);
            break;
        case STATE_LOCKED:
            Outputs_Init();
            LEDs_SetLocked();
            Servo_Close();
            UI_Update(state);
            break;
        case STATE_PIN_ENTRY:
            UI_ShowPinEntry(entered_pin, pin_index, attempts, current_digit);
            break;
        case STATE_WRONG_PIN:
            UI_ShowMessage("PIN ERRATO", NULL);
            Buzzer_Beep(100);
            break;
        case STATE_LOCKOUT:
            lockout_until_ms = HAL_GetTick() + 10000;
            UI_ShowMessage("LOCKOUT", "10s");
            break;
        case STATE_UNLOCKED:
            Servo_Open();
            unlocked_until_ms = HAL_GetTick() + 5000;
            LEDs_SetUnlocked();
            UI_ShowMessage("ACCESSO CONSENTITO", NULL);
            break;
        case STATE_ALARM:
            UI_ShowMessage("ALLARME MANOMISSIONE", NULL);
            Buzzer_On();
            break;
    }
}
