#ifndef INC_SMART_LOCK_H_
#define INC_SMART_LOCK_H_

/*
 * Inizializza lo stato e le variabili
 * della Smart Lock.
 */
void SmartLock_Init(void);

/*
 * Esegue un ciclo della macchina a stati.
 * Deve essere chiamata continuamente nel while principale.
 */
void SmartLock_Process(void);

#endif /* INC_SMART_LOCK_H_ */
