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
void SmartLock_EncoderRotate(int8_t delta);
void SmartLock_EncoderButton(void);
void SmartLock_UserButton(void);
void SmartLock_LDR_Update(uint16_t value);
void SmartLock_ResetAlarm(void);

#endif
