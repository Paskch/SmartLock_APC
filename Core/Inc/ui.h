#ifndef UI_H
#define UI_H

#include <stdint.h>

void UI_Init(void);
void UI_ShowMenu(uint8_t selected_option);
void UI_ShowPinEntry(
    const char *title,
    uint8_t index,
    uint8_t digit,
    uint8_t attempts_left,
    uint8_t show_attempts
);
void UI_ShowWrongPin(uint8_t attempts_left);
void UI_ShowLockout(uint8_t seconds);
void UI_ShowPinCorrect(void);
void UI_ShowUnlocked(void);
void UI_ShowClosing(void);
void UI_ShowRearm(void);
void UI_ShowPinMismatch(void);
void UI_ShowPinChanged(void);
void UI_ShowPinSaveError(void);
void UI_ShowAlarm(void);

void UI_ShowFactoryResetCountdown(uint8_t seconds);
void UI_ShowFactoryResetDone(void);

#endif /* UI_H */
