#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/*
 * =========================================================================
 * SELEZIONE DEL PROFILO HARDWARE
 * =========================================================================
 *
 * Deve essere attivo UN SOLO profilo.
 *
 * DANIELE:
 *  - servo a rotazione continua;
 *  - buzzer pilotato mantenendo PB0 alto.
 *
 * PASQUALE:
 *  - servo posizionale;
 *  - buzzer pilotato tramite onda quadra generata dal SysTick.
 *
 * La presenza della fotoresistenza e' configurata separatamente
 * tramite APP_USE_REAL_LDR.
 */

#define SMART_LOCK_PROFILE_DANIELE
/*#define SMART_LOCK_PROFILE_PASQUALE*/


/*
 * Controllo: non devono essere attivi contemporaneamente entrambi i profili.
 */
#if defined(SMART_LOCK_PROFILE_DANIELE) && defined(SMART_LOCK_PROFILE_PASQUALE)
#error "Selezionare un solo profilo hardware"
#endif

/*
 * Controllo: deve essere selezionato almeno un profilo.
 */
#if !defined(SMART_LOCK_PROFILE_DANIELE) && !defined(SMART_LOCK_PROFILE_PASQUALE)
#error "Selezionare un profilo hardware in app_config.h"
#endif


/* ========================================================================= */
/* PROFILO DANIELE                                                          */
/* ========================================================================= */

#if defined(SMART_LOCK_PROFILE_DANIELE)

/* Servo a rotazione continua. */
#define APP_SERVO_CONTINUOUS_ROTATION    1U

/*
 * Il buzzer viene attivato mantenendo PB0 alto.
 * Il circuito di pilotaggio e' realizzato esternamente tramite transistor.
 */
#define APP_BUZZER_GENERATE_TONE         0U


/* ========================================================================= */
/* PROFILO PASQUALE                                                         */
/* ========================================================================= */

#elif defined(SMART_LOCK_PROFILE_PASQUALE)

/* Servo posizionale. */
#define APP_SERVO_CONTINUOUS_ROTATION    0U

/*
 * Il buzzer viene pilotato tramite onda quadra generata dal SysTick.
 */
#define APP_BUZZER_GENERATE_TONE         1U

#endif


/* ========================================================================= */
/* CONFIGURAZIONE FOTORESISTENZA / SENSORE ANTIMANOMISSIONE                */
/* ========================================================================= */

/*
 * Questa configurazione e' indipendente dal profilo Daniele/Pasquale.
 *
 * 1U = usa realmente la fotoresistenza collegata a PA1 / ADC1_IN2.
 *      L'allarme viene quindi attivato dalla luce rilevata.
 *
 * 0U = fotoresistenza non presente.
 *      Il pulsante USER viene utilizzato per simulare una manomissione.
 *
 * Daniele, con fotoresistenza montata:
 *      APP_USE_REAL_LDR = 1U
 *
 * Pasquale, senza fotoresistenza:
 *      APP_USE_REAL_LDR = 0U
 *
 * Se in futuro Pasquale monta la fotoresistenza, deve semplicemente
 * cambiare questo valore da 0U a 1U.
 */
#define APP_USE_REAL_LDR                 1U


/*
 * La simulazione della manomissione tramite USER viene configurata
 * automaticamente in base alla presenza della fotoresistenza.
 */
#if APP_USE_REAL_LDR

/* Fotoresistenza presente: USER non simula la manomissione. */
#define APP_USER_BUTTON_TAMPER_MOCK      0U

#else

/* Fotoresistenza assente: USER simula la manomissione. */
#define APP_USER_BUTTON_TAMPER_MOCK      1U

#endif


/* ========================================================================= */
/* CONFIGURAZIONE COMUNE                                                    */
/* ========================================================================= */


/* ------------------------------------------------------------------------- */
/* PIN                                                                       */
/* ------------------------------------------------------------------------- */

#define APP_PIN_LENGTH                   4U
#define APP_MAX_PIN_ATTEMPTS             3U
#define APP_LOCKOUT_TIME_MS              20000U


/* ------------------------------------------------------------------------- */
/* FACTORY RESET DEL PIN                                                    */
/* ------------------------------------------------------------------------- */

/*
 * SW dell'encoder tenuto premuto all'avvio/reset per 5 secondi:
 * il PIN memorizzato in Flash viene riportato al valore di default 1234.
 */
#define APP_FACTORY_RESET_HOLD_MS        5000U

/*
 * Tempo durante il quale viene mostrato il messaggio di conferma
 * dopo il ripristino del PIN.
 */
#define APP_FACTORY_RESET_FEEDBACK_MS    1500U


/* ------------------------------------------------------------------------- */
/* MEMORIZZAZIONE DEL PIN IN FLASH                                          */
/* ------------------------------------------------------------------------- */

/* Il nuovo PIN viene salvato permanentemente nella Flash. */
#define APP_PIN_STORAGE_USE_FLASH        1U

/*
 * Indirizzo dell'ultima pagina Flash da 2 KiB dello STM32F303VCT6.
 * Questa pagina deve rimanere riservata tramite linker script.
 */
#define APP_PIN_FLASH_PAGE_ADDRESS       0x0803F800U


/* ------------------------------------------------------------------------- */
/* FOTORESISTENZA                                                           */
/* ------------------------------------------------------------------------- */

/*
 * Soglia oltre la quale viene considerata presente luce
 * e puo' essere rilevata una manomissione.
 */
#define APP_LDR_ALARM_ON_THRESHOLD       1000U

/*
 * Soglia di ritorno al buio.
 *
 * E' piu' bassa della soglia di attivazione dell'allarme
 * per realizzare un'isteresi:
 *  - sopra 1000 viene rilevata la luce;
 *  - sotto 700 viene rilevato nuovamente il buio.
 *
 * Questo evita commutazioni ripetute quando il valore ADC
 * oscilla vicino alla soglia.
 */
#define APP_LDR_ALARM_OFF_THRESHOLD      700U

/* Periodo di campionamento della fotoresistenza. */
#define APP_LDR_SAMPLE_PERIOD_MS         20U

/*
 * La luce deve rimanere presente per almeno 150 ms
 * prima di far scattare l'allarme.
 */
#define APP_LDR_LIGHT_CONFIRM_MS         150U

/*
 * Il buio deve rimanere stabile per almeno 500 ms
 * prima di considerare nuovamente chiusa la scatola.
 */
#define APP_LDR_DARK_CONFIRM_MS          500U


/* ------------------------------------------------------------------------- */
/* SERVO A ROTAZIONE CONTINUA - DANIELE                                    */
/* ------------------------------------------------------------------------- */

/*
 * Valori PWM calibrati sul servo a rotazione continua.
 *
 * 1500 us = stop
 * 1100 us = apertura
 * 1900 us = chiusura
 */
#define APP_SERVO_CONT_STOP_US           1500U
#define APP_SERVO_CONT_OPEN_US           1100U
#define APP_SERVO_CONT_CLOSE_US          1900U

/*
 * Tempi di movimento separati.
 *
 * Apertura e chiusura vengono calibrate indipendentemente per compensare
 * eventuali differenze di velocita' nei due versi.
 */
#define APP_SERVO_CONT_OPEN_TIME_MS      400U
#define APP_SERVO_CONT_CLOSE_TIME_MS     300U


/* ------------------------------------------------------------------------- */
/* SERVO POSIZIONALE - PASQUALE                                            */
/* ------------------------------------------------------------------------- */

/*
 * Valori PWM per il servo posizionale.
 */
#define APP_SERVO_POS_CLOSED_US          1000U
#define APP_SERVO_POS_OPEN_US            2000U

/*
 * Tempo concesso al servo posizionale per raggiungere la nuova posizione.
 */
#define APP_SERVO_POS_SETTLE_TIME_MS     500U


#endif /* APP_CONFIG_H */
