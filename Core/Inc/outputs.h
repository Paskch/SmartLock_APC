#ifndef OUTPUTS_H
#define OUTPUTS_H

#include <stdint.h>

void Outputs_Init(void);
void Outputs_AllOff(void);
void Outputs_Process(void);
void Outputs_SysTick(void);

void LEDs_AllOff(void);
void LEDs_SetLocked(void);
void LEDs_SetUnlocked(void);
void LEDs_SetError(void);
void LEDs_SetAlarm(void);

void Buzzer_On(void);
void Buzzer_Off(void);
void Buzzer_Beep(uint32_t ms);
void Buzzer_DoubleBeep(void);

#endif /* OUTPUTS_H */
