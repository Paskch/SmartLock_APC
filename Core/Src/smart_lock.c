/*
 * smart_lock.c — Macchina a stati completa della Smart Lock.
 *
 * Funzioni principali:
 *  - menu SBLOCCA / MODIFICA PIN;
 *  - verifica del PIN con massimo tre tentativi;
 *  - blocco di 20 secondi con countdown;
 *  - modifica del PIN con verifica del vecchio PIN e doppia immissione;
 *  - salvataggio permanente del PIN nella Flash;
 *  - factory reset del PIN a 1234 mantenendo SW premuto per 5 secondi all'avvio;
 *  - apertura autorizzata, chiusura tramite pulsante USER;
 *  - reset dell'inserimento corrente senza consumare tentativi;
 *  - allarme tramite vero LDR oppure tramite USER, secondo il profilo hardware.
 */

#include "smart_lock.h"
#include "app_config.h"
#include "encoder.h"
#include "ldr.h"
#include "outputs.h"
#include "pin_storage.h"
#include "servo.h"
#include "ui.h"
#include "main.h"
#include <string.h>

#define WRONG_LED_TOGGLE_MS       200U
#define WRONG_LED_TOGGLE_COUNT    6U   /* 3 lampeggi completi */
#define ALARM_LED_TOGGLE_MS       250U
#define LOCKOUT_LED_TOGGLE_MS     250U
#define FEEDBACK_TIME_MS          1500U
#define UNLOCK_FEEDBACK_TIME_MS   900U
#define REARM_MOCK_DELAY_MS       500U

typedef enum
{
    AUTH_FOR_UNLOCK = 0,
    AUTH_FOR_PIN_CHANGE
} AuthenticationPurpose;

static const uint8_t default_pin[APP_PIN_LENGTH] = {1U, 2U, 3U, 4U};

static LockState state = STATE_INIT;
static AuthenticationPurpose auth_purpose = AUTH_FOR_UNLOCK;

static uint8_t current_pin[APP_PIN_LENGTH];
static uint8_t entered_pin[APP_PIN_LENGTH];
static uint8_t new_pin[APP_PIN_LENGTH];
static uint8_t pin_index = 0U;
static uint8_t current_digit = 0U;

static uint8_t attempts_used = 0U;
static uint8_t menu_option = 0U;
static uint8_t alarm_armed = 1U;

static uint32_t timed_until_ms = 0U;
static uint32_t last_led_toggle_ms = 0U;
static uint8_t led_toggle_count = 0U;
static uint8_t last_countdown = 0xFFU;

static uint32_t factory_reset_started_ms = 0U;

#if APP_USE_REAL_LDR
static uint32_t last_ldr_sample_ms = 0U;
static uint32_t light_started_ms = 0U;
static uint32_t dark_started_ms = 0U;
#endif
static uint8_t light_pending = 0U;
static uint8_t dark_pending = 0U;

static volatile uint8_t user_button_pending = 0U;

static uint8_t deadline_reached(uint32_t now, uint32_t deadline)
{
    return ((int32_t)(now - deadline) >= 0) ? 1U : 0U;
}

static uint8_t attempts_left(void)
{
    if (attempts_used >= APP_MAX_PIN_ATTEMPTS)
    {
        return 0U;
    }

    return (uint8_t)(APP_MAX_PIN_ATTEMPTS - attempts_used);
}

static void reset_pin_entry(void)
{
    memset(entered_pin, 0, sizeof(entered_pin));
    pin_index = 0U;
    current_digit = 0U;
    Encoder_ClearEvents();
}

static uint8_t pins_equal(
    const uint8_t first[APP_PIN_LENGTH],
    const uint8_t second[APP_PIN_LENGTH]
)
{
    uint8_t i;

    for (i = 0U; i < APP_PIN_LENGTH; i++)
    {
        if (first[i] != second[i])
        {
            return 0U;
        }
    }

    return 1U;
}

static void copy_pin(
    uint8_t destination[APP_PIN_LENGTH],
    const uint8_t source[APP_PIN_LENGTH]
)
{
    uint8_t i;

    for (i = 0U; i < APP_PIN_LENGTH; i++)
    {
        destination[i] = source[i];
    }
}

static const char *authentication_title(void)
{
    return (auth_purpose == AUTH_FOR_UNLOCK)
        ? "PIN PER SBLOCCO"
        : "PIN ATTUALE";
}

static void show_current_pin_entry(void)
{
    switch (state)
    {
        case STATE_PIN_ENTRY:
            UI_ShowPinEntry(
                authentication_title(),
                pin_index,
                current_digit,
                attempts_left(),
                1U
            );
            break;

        case STATE_NEW_PIN_ENTRY:
            UI_ShowPinEntry(
                "NUOVO PIN",
                pin_index,
                current_digit,
                0U,
                0U
            );
            break;

        case STATE_CONFIRM_NEW_PIN:
            UI_ShowPinEntry(
                "CONFERMA PIN",
                pin_index,
                current_digit,
                0U,
                0U
            );
            break;

        default:
            break;
    }
}

static void change_state(LockState new_state)
{
    uint32_t now = HAL_GetTick();

    state = new_state;
    last_countdown = 0xFFU;
    last_led_toggle_ms = now;
    led_toggle_count = 0U;
    Encoder_ClearEvents();

    switch (new_state)
    {
        case STATE_INIT:
            break;

        case STATE_FACTORY_RESET_WAIT:
            /*
             * Modalita' speciale di manutenzione.
             * L'allarme resta disabilitato durante il countdown.
             */
            alarm_armed = 0U;
            Buzzer_Off();
            LEDs_AllOff();

            factory_reset_started_ms = now;

            last_countdown =
                (uint8_t)((APP_FACTORY_RESET_HOLD_MS + 999U) / 1000U);

            UI_ShowFactoryResetCountdown(last_countdown);
            break;

        case STATE_FACTORY_RESET_DONE:
            /*
             * Il PIN e' stato riportato correttamente a 1234.
             * Mostra la conferma prima di tornare al menu.
             */
            alarm_armed = 0U;

            timed_until_ms =
                now + APP_FACTORY_RESET_FEEDBACK_MS;

            LEDs_SetLocked();
            Buzzer_DoubleBeep();
            UI_ShowFactoryResetDone();
            break;

        case STATE_MENU:
            alarm_armed = 1U;
            reset_pin_entry();
            Buzzer_Off();
            LEDs_SetLocked();
            UI_ShowMenu(menu_option);
            break;

        case STATE_PIN_ENTRY:
            alarm_armed = 1U;
            reset_pin_entry();
            LEDs_SetLocked();
            show_current_pin_entry();
            break;

        case STATE_WRONG_PIN:
            alarm_armed = 1U;
            /* Parte dal rosso acceso: sei toggle producono tre lampeggi. */
            LEDs_SetLocked();
            Buzzer_Beep(300U);
            UI_ShowWrongPin(attempts_left());
            break;

        case STATE_LOCKOUT:
            alarm_armed = 1U;
            reset_pin_entry();
            timed_until_ms = now + APP_LOCKOUT_TIME_MS;
            LEDs_AllOff();
            UI_ShowLockout((uint8_t)(APP_LOCKOUT_TIME_MS / 1000U));
            break;

        case STATE_NEW_PIN_ENTRY:
            alarm_armed = 1U;
            reset_pin_entry();
            LEDs_SetLocked();
            show_current_pin_entry();
            break;

        case STATE_CONFIRM_NEW_PIN:
            alarm_armed = 1U;
            reset_pin_entry();
            LEDs_SetLocked();
            show_current_pin_entry();
            break;

        case STATE_PIN_MISMATCH:
            alarm_armed = 1U;
            timed_until_ms = now + FEEDBACK_TIME_MS;
            Buzzer_Beep(250U);
            UI_ShowPinMismatch();
            break;

        case STATE_PIN_CHANGED:
            alarm_armed = 1U;
            timed_until_ms = now + FEEDBACK_TIME_MS;
            Buzzer_DoubleBeep();
            UI_ShowPinChanged();
            break;

        case STATE_PIN_SAVE_ERROR:
            alarm_armed = 1U;
            timed_until_ms = now + FEEDBACK_TIME_MS;
            Buzzer_Beep(500U);
            UI_ShowPinSaveError();
            break;

        case STATE_UNLOCKING:
            /* Disarma prima di muovere il servo e far entrare luce. */
            alarm_armed = 0U;
            timed_until_ms = now + UNLOCK_FEEDBACK_TIME_MS;
            LEDs_SetUnlocked();
            Buzzer_DoubleBeep();
            UI_ShowPinCorrect();
            Servo_Open();
            break;

        case STATE_UNLOCKED:
            alarm_armed = 0U;
            LEDs_SetUnlocked();
            UI_ShowUnlocked();
            break;

        case STATE_CLOSING:
            alarm_armed = 0U;
            Buzzer_Off();
            UI_ShowClosing();
            Servo_Close();
            break;

        case STATE_REARM_DELAY:
            alarm_armed = 0U;
            dark_pending = 0U;
            timed_until_ms = now + REARM_MOCK_DELAY_MS;
            LEDs_SetLocked();
            UI_ShowRearm();
            break;

        case STATE_ALARM:
            alarm_armed = 1U;
            light_pending = 0U;
            dark_pending = 0U;
            LEDs_AllOff();
            Buzzer_On();
            UI_ShowAlarm();
            break;

        default:
            state = STATE_MENU;
            break;
    }
}

static void return_after_alarm(void)
{
    Buzzer_Off();

    /* Non permette di aggirare il blocco aprendo e richiudendo la scatola. */
    if (attempts_used >= APP_MAX_PIN_ATTEMPTS)
    {
        change_state(STATE_LOCKOUT);
    }
    else
    {
        change_state(STATE_MENU);
    }
}

static void process_ldr(uint32_t now)
{
#if APP_USE_REAL_LDR
    uint16_t ldr_value;

    if ((now - last_ldr_sample_ms) < APP_LDR_SAMPLE_PERIOD_MS)
    {
        return;
    }

    last_ldr_sample_ms = now;
    ldr_value = LDR_Read();

    if ((state == STATE_REARM_DELAY) && !alarm_armed)
    {
        if (ldr_value <= APP_LDR_ALARM_OFF_THRESHOLD)
        {
            if (!dark_pending)
            {
                dark_pending = 1U;
                dark_started_ms = now;
            }
            else if ((now - dark_started_ms) >= APP_LDR_DARK_CONFIRM_MS)
            {
                dark_pending = 0U;
                alarm_armed = 1U;
                change_state(STATE_MENU);
            }
        }
        else
        {
            dark_pending = 0U;
        }

        return;
    }

    if (state == STATE_ALARM)
    {
        if (ldr_value <= APP_LDR_ALARM_OFF_THRESHOLD)
        {
            if (!dark_pending)
            {
                dark_pending = 1U;
                dark_started_ms = now;
            }
            else if ((now - dark_started_ms) >= APP_LDR_DARK_CONFIRM_MS)
            {
                dark_pending = 0U;
                return_after_alarm();
            }
        }
        else
        {
            dark_pending = 0U;
        }

        return;
    }

    if (alarm_armed)
    {
        if (ldr_value >= APP_LDR_ALARM_ON_THRESHOLD)
        {
            if (!light_pending)
            {
                light_pending = 1U;
                light_started_ms = now;
            }
            else if ((now - light_started_ms) >= APP_LDR_LIGHT_CONFIRM_MS)
            {
                light_pending = 0U;
                change_state(STATE_ALARM);
            }
        }
        else
        {
            light_pending = 0U;
        }
    }
#else
    (void)now;
#endif
}

static void update_digit_from_encoder(int8_t step)
{
    int16_t value;

    value = (int16_t)current_digit + (int16_t)step;

    while (value < 0)
    {
        value += 10;
    }

    current_digit = (uint8_t)(value % 10);
    entered_pin[pin_index] = current_digit;
    show_current_pin_entry();
}

static void complete_authentication_pin(void)
{
    if (pins_equal(entered_pin, current_pin))
    {
        attempts_used = 0U;

        if (auth_purpose == AUTH_FOR_UNLOCK)
        {
            change_state(STATE_UNLOCKING);
        }
        else
        {
            change_state(STATE_NEW_PIN_ENTRY);
        }
    }
    else
    {
        if (attempts_used < APP_MAX_PIN_ATTEMPTS)
        {
            attempts_used++;
        }

        change_state(STATE_WRONG_PIN);
    }
}

static void confirm_current_digit(void)
{
    entered_pin[pin_index] = current_digit;
    pin_index++;
    current_digit = 0U;

    if (pin_index < APP_PIN_LENGTH)
    {
        show_current_pin_entry();
        return;
    }

    switch (state)
    {
        case STATE_PIN_ENTRY:
            complete_authentication_pin();
            break;

        case STATE_NEW_PIN_ENTRY:
            copy_pin(new_pin, entered_pin);
            change_state(STATE_CONFIRM_NEW_PIN);
            break;

        case STATE_CONFIRM_NEW_PIN:
            if (pins_equal(entered_pin, new_pin))
            {
                if (PinStorage_Save(new_pin))
                {
                    copy_pin(current_pin, new_pin);
                    attempts_used = 0U;
                    change_state(STATE_PIN_CHANGED);
                }
                else
                {
                    change_state(STATE_PIN_SAVE_ERROR);
                }
            }
            else
            {
                change_state(STATE_PIN_MISMATCH);
            }
            break;

        default:
            break;
    }
}

static void handle_user_button(void)
{
    if (!user_button_pending)
    {
        return;
    }

    user_button_pending = 0U;

    switch (state)
    {
        case STATE_PIN_ENTRY:
        case STATE_NEW_PIN_ENTRY:
        case STATE_CONFIRM_NEW_PIN:
            /* Reset dell'inserimento senza modificare attempts_used. */
            reset_pin_entry();
            show_current_pin_entry();
            break;

        case STATE_UNLOCKED:
            change_state(STATE_CLOSING);
            break;

        case STATE_ALARM:
#if APP_USER_BUTTON_TAMPER_MOCK
            return_after_alarm();
#endif
            break;

        case STATE_MENU:
        case STATE_WRONG_PIN:
        case STATE_LOCKOUT:
        case STATE_PIN_MISMATCH:
        case STATE_PIN_CHANGED:
        case STATE_PIN_SAVE_ERROR:
#if APP_USER_BUTTON_TAMPER_MOCK
            change_state(STATE_ALARM);
#endif
            break;

        default:
            break;
    }
}

void SmartLock_Init(void)
{
    uint8_t sw_pressed_at_boot;

    Servo_Init();
    Outputs_Init();
    UI_Init();
    Encoder_Init();
    LDR_Init();

    /*
     * Legge direttamente il livello del pulsante SW.
     *
     * SW utilizza il pull-up:
     * GPIO_PIN_RESET = pulsante premuto
     * GPIO_PIN_SET   = pulsante rilasciato
     *
     * La lettura diretta e' necessaria per capire se SW era gia'
     * premuto al momento del RESET.
     */
    sw_pressed_at_boot =
        (HAL_GPIO_ReadPin(ENC_SW_GPIO_Port, ENC_SW_Pin) == GPIO_PIN_RESET)
        ? 1U
        : 0U;

    /*
     * Carica il PIN memorizzato.
     * Se la Flash non contiene un PIN valido, usa 1234.
     */
    if (!PinStorage_Load(current_pin))
    {
        copy_pin(current_pin, default_pin);

        /* Primo avvio: salva il PIN predefinito 1234. */
        (void)PinStorage_Save(current_pin);
    }

    attempts_used = 0U;
    menu_option = 0U;

    /*
     * Se SW era gia' premuto durante l'avvio,
     * entra nella procedura di Factory Reset.
     */
    if (sw_pressed_at_boot)
    {
        change_state(STATE_FACTORY_RESET_WAIT);
    }
    else
    {
        alarm_armed = 1U;
        change_state(STATE_MENU);
    }
}


void SmartLock_Process(void)
{
    uint32_t now = HAL_GetTick();
    int8_t encoder_step;
    uint8_t encoder_button;

    Servo_Process();
    Outputs_Process();

    /*
     * ---------------------------------------------------------------------
     * FACTORY RESET DEL PIN
     * ---------------------------------------------------------------------
     *
     * Questa modalita' puo' essere raggiunta solamente se SW era gia'
     * premuto durante l'avvio/reset della scheda.
     */
    if (state == STATE_FACTORY_RESET_WAIT)
    {
        uint32_t elapsed;
        uint8_t remaining;

        /*
         * Se SW viene rilasciato prima dei 5 secondi,
         * il reset viene annullato.
         */
        if (HAL_GPIO_ReadPin(ENC_SW_GPIO_Port, ENC_SW_Pin) != GPIO_PIN_RESET)
        {
            alarm_armed = 1U;
            change_state(STATE_MENU);
            return;
        }

        elapsed = now - factory_reset_started_ms;

        /*
         * SW e' rimasto premuto per tutti i 5 secondi:
         * sovrascrive il PIN memorizzato con quello di default 1234.
         */
        if (elapsed >= APP_FACTORY_RESET_HOLD_MS)
        {
            if (PinStorage_Save(default_pin))
            {
                /*
                 * Aggiorna anche la copia del PIN presente in RAM.
                 */
                copy_pin(current_pin, default_pin);

                attempts_used = 0U;
                menu_option = 0U;

                change_state(STATE_FACTORY_RESET_DONE);
            }
            else
            {
                /*
                 * Eventuale errore durante la scrittura in Flash.
                 */
                change_state(STATE_PIN_SAVE_ERROR);
            }

            return;
        }

        /*
         * Calcola i secondi rimanenti.
         * Il +999 realizza l'arrotondamento verso l'alto.
         */
        remaining =
            (uint8_t)(
                ((APP_FACTORY_RESET_HOLD_MS - elapsed) + 999U) / 1000U
            );

        /*
         * Aggiorna l'OLED solo quando cambia il secondo visualizzato.
         */
        if (remaining != last_countdown)
        {
            last_countdown = remaining;
            UI_ShowFactoryResetCountdown(remaining);
        }

        return;
    }

    /*
     * Dopo il reset riuscito mostra per 1,5 secondi
     * il messaggio di conferma.
     */
    if (state == STATE_FACTORY_RESET_DONE)
    {
        if (deadline_reached(now, timed_until_ms))
        {
            alarm_armed = 1U;
            change_state(STATE_MENU);
        }

        return;
    }

    process_ldr(now);

    encoder_step = Encoder_GetStep();
    encoder_button = Encoder_GetButton();

    if ((state == STATE_MENU) && (encoder_step != 0))
    {
        int16_t selection = (int16_t)menu_option + (int16_t)encoder_step;

        while (selection < 0)
        {
            selection += 2;
        }

        menu_option = (uint8_t)(selection % 2);
        UI_ShowMenu(menu_option);
    }
    else if (((state == STATE_PIN_ENTRY) ||
              (state == STATE_NEW_PIN_ENTRY) ||
              (state == STATE_CONFIRM_NEW_PIN)) &&
             (encoder_step != 0))
    {
        update_digit_from_encoder(encoder_step);
    }

    if (encoder_button)
    {
        switch (state)
        {
            case STATE_MENU:
                if (menu_option == 0U)
                {
                    auth_purpose = AUTH_FOR_UNLOCK;
                }
                else
                {
                    auth_purpose = AUTH_FOR_PIN_CHANGE;
                }

                change_state(STATE_PIN_ENTRY);
                break;

            case STATE_PIN_ENTRY:
            case STATE_NEW_PIN_ENTRY:
            case STATE_CONFIRM_NEW_PIN:
                confirm_current_digit();
                break;

            default:
                break;
        }
    }

    handle_user_button();

    now = HAL_GetTick();

    if (state == STATE_WRONG_PIN)
    {
        if ((now - last_led_toggle_ms) >= WRONG_LED_TOGGLE_MS)
        {
            last_led_toggle_ms = now;
            LEDs_SetError();
            led_toggle_count++;

            if (led_toggle_count >= WRONG_LED_TOGGLE_COUNT)
            {
                if (attempts_used >= APP_MAX_PIN_ATTEMPTS)
                {
                    change_state(STATE_LOCKOUT);
                }
                else
                {
                    change_state(STATE_PIN_ENTRY);
                }
            }
        }
    }

    if (state == STATE_LOCKOUT)
    {
        uint8_t remaining;

        if (deadline_reached(now, timed_until_ms))
        {
            attempts_used = 0U;
            change_state(STATE_MENU);
        }
        else
        {
            remaining =
                (uint8_t)(((timed_until_ms - now) + 999U) / 1000U);

            if (remaining != last_countdown)
            {
                last_countdown = remaining;
                UI_ShowLockout(remaining);
            }

            if ((now - last_led_toggle_ms) >= LOCKOUT_LED_TOGGLE_MS)
            {
                last_led_toggle_ms = now;
                LEDs_SetError();
            }
        }
    }

    if ((state == STATE_PIN_MISMATCH) &&
        deadline_reached(now, timed_until_ms))
    {
        change_state(STATE_NEW_PIN_ENTRY);
    }

    if (((state == STATE_PIN_CHANGED) ||
         (state == STATE_PIN_SAVE_ERROR)) &&
        deadline_reached(now, timed_until_ms))
    {
        change_state(STATE_MENU);
    }

    if ((state == STATE_UNLOCKING) &&
        !Servo_IsBusy() &&
        deadline_reached(now, timed_until_ms))
    {
        change_state(STATE_UNLOCKED);
    }

    if ((state == STATE_CLOSING) && !Servo_IsBusy())
    {
        change_state(STATE_REARM_DELAY);
    }

#if !APP_USE_REAL_LDR
    if ((state == STATE_REARM_DELAY) &&
        deadline_reached(now, timed_until_ms))
    {
        alarm_armed = 1U;
        change_state(STATE_MENU);
    }
#endif

    if ((state == STATE_ALARM) &&
        ((now - last_led_toggle_ms) >= ALARM_LED_TOGGLE_MS))
    {
        last_led_toggle_ms = now;
        LEDs_SetAlarm();
    }
}

void SmartLock_OnUserButton(void)
{
    user_button_pending = 1U;
}
