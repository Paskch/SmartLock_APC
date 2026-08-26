#ifndef SMART_LOCK_H
#define SMART_LOCK_H

#include <stdint.h>

typedef enum
{
    STATE_INIT = 0,

    STATE_FACTORY_RESET_WAIT,
    STATE_FACTORY_RESET_DONE,

    STATE_MENU,
    STATE_PIN_ENTRY,
    STATE_WRONG_PIN,
    STATE_LOCKOUT,
    STATE_NEW_PIN_ENTRY,
    STATE_CONFIRM_NEW_PIN,
    STATE_PIN_MISMATCH,
    STATE_PIN_CHANGED,
    STATE_PIN_SAVE_ERROR,
    STATE_UNLOCKING,
    STATE_UNLOCKED,
    STATE_CLOSING,
    STATE_REARM_DELAY,
    STATE_ALARM
} LockState;

void SmartLock_Init(void);
void SmartLock_Process(void);
void SmartLock_OnUserButton(void);

#endif /* SMART_LOCK_H */
