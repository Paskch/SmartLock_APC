#ifndef UI_H
#define UI_H

#include <stdint.h>

void UI_Init(void);
void UI_ShowLocked(void);
void UI_ShowPinEntry(uint8_t *entered, uint8_t index, uint8_t digit, uint8_t attempts);
void UI_ShowWrongPin(void);
void UI_ShowLockout(uint8_t seconds);
void UI_ShowUnlocked(uint8_t seconds);
void UI_ShowAlarm(void);

#endif /* UI_H */
