#include "smart_lock.h"

/*
 * Stati principali della Smart Lock.
 */
typedef enum
{
    /* Menu: SBLOCCA oppure MODIFICA PIN */
    SMART_LOCK_STATE_MENU = 0,

    /*
     * Inserimento del PIN attuale.
     * Può servire per lo sblocco oppure
     * per autorizzare la modifica del PIN.
     */
    SMART_LOCK_STATE_PIN_ENTRY,

    /* Segnalazione del PIN errato */
    SMART_LOCK_STATE_WRONG_PIN_FEEDBACK,

    /* Blocco di 20 secondi dopo tre errori */
    SMART_LOCK_STATE_LOCKOUT,

    /* Inserimento del nuovo PIN */
    SMART_LOCK_STATE_NEW_PIN_ENTRY,

    /* Conferma del nuovo PIN */
    SMART_LOCK_STATE_CONFIRM_NEW_PIN,

    /* I due nuovi PIN non coincidono */
    SMART_LOCK_STATE_PIN_MISMATCH_FEEDBACK,

    /* Nuovo PIN salvato correttamente */
    SMART_LOCK_STATE_PIN_CHANGED_FEEDBACK,

    /* Movimento del servo in apertura */
    SMART_LOCK_STATE_UNLOCKING,

    /* Cassaforte aperta e allarme disattivato */
    SMART_LOCK_STATE_UNLOCKED,

    /* Movimento del servo in chiusura */
    SMART_LOCK_STATE_CLOSING,

    /*
     * Attesa dopo la chiusura prima
     * di riarmare il fotoresistore.
     */
    SMART_LOCK_STATE_REARM_DELAY,

    /* Apertura non autorizzata rilevata */
    SMART_LOCK_STATE_ALARM

} SmartLockState;


/* Stato attuale della macchina a stati */
static SmartLockState current_state =
    SMART_LOCK_STATE_MENU;


/*
 * Inizializza la macchina a stati.
 */
void SmartLock_Init(void)
{
    current_state = SMART_LOCK_STATE_MENU;
}


/*
 * Esegue la logica associata allo stato corrente.
 *
 * Per ora i singoli stati sono vuoti.
 * Verranno implementati progressivamente.
 */
void SmartLock_Process(void)
{
    switch (current_state)
    {
        case SMART_LOCK_STATE_MENU:
            break;

        case SMART_LOCK_STATE_PIN_ENTRY:
            break;

        case SMART_LOCK_STATE_WRONG_PIN_FEEDBACK:
            break;

        case SMART_LOCK_STATE_LOCKOUT:
            break;

        case SMART_LOCK_STATE_NEW_PIN_ENTRY:
            break;

        case SMART_LOCK_STATE_CONFIRM_NEW_PIN:
            break;

        case SMART_LOCK_STATE_PIN_MISMATCH_FEEDBACK:
            break;

        case SMART_LOCK_STATE_PIN_CHANGED_FEEDBACK:
            break;

        case SMART_LOCK_STATE_UNLOCKING:
            break;

        case SMART_LOCK_STATE_UNLOCKED:
            break;

        case SMART_LOCK_STATE_CLOSING:
            break;

        case SMART_LOCK_STATE_REARM_DELAY:
            break;

        case SMART_LOCK_STATE_ALARM:
            break;

        /*
         * Protezione nel caso in cui lo stato
         * assuma accidentalmente un valore non valido.
         */
        default:
            current_state = SMART_LOCK_STATE_MENU;
            break;
    }
}


