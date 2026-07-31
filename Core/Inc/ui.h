#ifndef UI_H
#define UI_H
#include "smart_lock.h"

void UI_Init(void);
void UI_Update(LockState state);
void UI_ShowPinEntry(uint8_t *entered, uint8_t index, uint8_t attempts, uint8_t current_digit);
void UI_ShowMessage(const char *line1, const char *line2);

#endif
