#include "ui.h"
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include <stdio.h>

void UI_Init(void) {
    ssd1306_Init();
    ssd1306_Fill(Black);
    ssd1306_UpdateScreen();
}

void UI_Update(LockState state) {
    ssd1306_Fill(Black);
    switch(state) {
        case STATE_INIT:
            ssd1306_SetCursor(2,0);
            ssd1306_WriteString("INIT...", Font_11x18, White);
            break;
        case STATE_LOCKED:
            ssd1306_SetCursor(2,0);
            ssd1306_WriteString("STATO: LOCKED", Font_7x10, White);
            break;
        case STATE_PIN_ENTRY:
            ssd1306_SetCursor(2,0);
            ssd1306_WriteString("INSERT PIN", Font_7x10, White);
            break;
        case STATE_WRONG_PIN:
            ssd1306_SetCursor(2,0);
            ssd1306_WriteString("PIN ERRATO", Font_11x18, White);
            break;
        case STATE_LOCKOUT:
            ssd1306_SetCursor(2,0);
            ssd1306_WriteString("LOCKOUT", Font_11x18, White);
            break;
        case STATE_UNLOCKED:
            ssd1306_SetCursor(2,0);
            ssd1306_WriteString("ACCESSO CONSENTITO", Font_11x18, White);
            break;
        case STATE_ALARM:
            ssd1306_SetCursor(2,0);
            ssd1306_WriteString("ALLARME MANOMISSIONE", Font_7x10, White);
            break;
    }
    ssd1306_UpdateScreen();
}

void UI_ShowPinEntry(uint8_t *entered, uint8_t index, uint8_t attempts, uint8_t current_digit) {
    char buf[32];
    ssd1306_Fill(Black);
    ssd1306_SetCursor(2,0);
    ssd1306_WriteString("PIN:", Font_7x10, White);
    for (int i=0;i<4;i++) {
        ssd1306_SetCursor(30 + i*18, 0);
        if (i < index) {
            ssd1306_WriteString("*", Font_11x18, White);
        } else if (i == index) {
            char c[2] = { (char)('0' + current_digit), 0 };
            ssd1306_WriteString(c, Font_11x18, White);
        } else {
            ssd1306_WriteString("_", Font_11x18, White);
        }
    }
    ssd1306_SetCursor(2, 40);
    sprintf(buf, "Tentativi: %d/3", attempts);
    ssd1306_WriteString(buf, Font_7x10, White);
    ssd1306_UpdateScreen();
}

void UI_ShowMessage(const char *line1, const char *line2) {
    ssd1306_Fill(Black);
    ssd1306_SetCursor(2,0);
    ssd1306_WriteString(line1, Font_11x18, White);
    if (line2) {
        ssd1306_SetCursor(2,30);
        ssd1306_WriteString(line2, Font_7x10, White);
    }
    ssd1306_UpdateScreen();
}
