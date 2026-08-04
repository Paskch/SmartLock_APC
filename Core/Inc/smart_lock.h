#ifndef SMART_LOCK_H
#define SMART_LOCK_H

#include <stdint.h>

typedef enum {
    STATE_INIT,
    STATE_LOCKED,
    STATE_PIN_ENTRY,
    STATE_WRONG_PIN,
    STATE_LOCKOUT,
    STATE_UNLOCKED,
    STATE_ALARM
} LockState;

void SmartLock_Init(void);
void SmartLock_Process(void);
void SmartLock_OnUserButton(void);  /* called from EXTI0 callback (PA0) */

#endif /* SMART_LOCK_H */
