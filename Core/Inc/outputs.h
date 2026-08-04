#ifndef OUTPUTS_H
#define OUTPUTS_H

#include <stdint.h>

void Outputs_Init(void);
void Outputs_AllOff(void);
void Outputs_Process(void);    /* call from main loop — non-blocking buzzer */
void Outputs_SysTick(void);   /* call from SysTick every 1 ms — tone gen   */

void LEDs_AllOff(void);
void LEDs_SetLocked(void);
void LEDs_SetUnlocked(void);
void LEDs_SetError(void);      /* toggle red LEDs    */
void LEDs_SetAlarm(void);      /* toggle red+orange  */

void Buzzer_On(void);
void Buzzer_Off(void);
void Buzzer_Beep(uint32_t ms); /* non-blocking beep  */

#endif /* OUTPUTS_H */
