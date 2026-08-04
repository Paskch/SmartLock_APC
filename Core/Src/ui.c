/*
 * ui.c — OLED SSD1306 128×64 display management
 *
 * Uses the afiskon/stm32-ssd1306 library (I2C on PB6/PB7, address 0x3C).
 * Each UI_Show* function redraws the full screen.
 */

#include "ui.h"
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include <stdio.h>

/* ------------------------------------------------------------------ */

void UI_Init(void)
{
    ssd1306_Init();
    ssd1306_Fill(Black);
    ssd1306_UpdateScreen();
}

/* ---- STATE_LOCKED ---- */
void UI_ShowLocked(void)
{
    ssd1306_Fill(Black);
    ssd1306_SetCursor(9, 0);
    ssd1306_WriteString("SMART LOCK", Font_11x18, White);
    ssd1306_SetCursor(31, 24);
    ssd1306_WriteString("CHIUSA", Font_11x18, White);
    ssd1306_SetCursor(8, 52);
    ssd1306_WriteString("Premi per il PIN", Font_7x10, White);
    ssd1306_UpdateScreen();
}

/* ---- STATE_PIN_ENTRY ---- */
void UI_ShowPinEntry(uint8_t *entered, uint8_t index, uint8_t digit, uint8_t attempts)
{
    char buf[20];

    ssd1306_Fill(Black);
    ssd1306_SetCursor(18, 0);
    ssd1306_WriteString("INSERISCI PIN", Font_7x10, White);

    /* Draw 4 digit slots at y=18, spaced 28 px apart */
    for (uint8_t i = 0; i < 4; i++)
    {
        uint8_t x = 12 + i * 28;
        ssd1306_SetCursor(x, 18);

        if (i < index) {
            ssd1306_WriteString("*", Font_11x18, White);
        } else if (i == index) {
            char c[2] = { (char)('0' + digit), '\0' };
            ssd1306_WriteString(c, Font_11x18, White);
        } else {
            ssd1306_WriteString("_", Font_11x18, White);
        }
    }

    /* Cursor indicator */
    ssd1306_SetCursor(14 + index * 28, 38);
    ssd1306_WriteString("^", Font_7x10, White);

    /* Attempts */
    sprintf(buf, "Tentativi: %d/%d", attempts, 3);
    ssd1306_SetCursor(15, 52);
    ssd1306_WriteString(buf, Font_7x10, White);

    ssd1306_UpdateScreen();
}

/* ---- STATE_WRONG_PIN ---- */
void UI_ShowWrongPin(void)
{
    ssd1306_Fill(Black);
    ssd1306_SetCursor(47, 4);
    ssd1306_WriteString("PIN", Font_11x18, White);
    ssd1306_SetCursor(25, 28);
    ssd1306_WriteString("ERRATO!", Font_11x18, White);
    ssd1306_UpdateScreen();
}

/* ---- STATE_LOCKOUT ---- */
void UI_ShowLockout(uint8_t seconds)
{
    char buf[8];

    ssd1306_Fill(Black);
    ssd1306_SetCursor(31, 0);
    ssd1306_WriteString("BLOCCO", Font_11x18, White);
    ssd1306_SetCursor(36, 26);
    ssd1306_WriteString("Attendi:", Font_7x10, White);
    sprintf(buf, "%2d s", seconds);
    ssd1306_SetCursor(42, 42);
    ssd1306_WriteString(buf, Font_11x18, White);
    ssd1306_UpdateScreen();
}

/* ---- STATE_UNLOCKED ---- */
void UI_ShowUnlocked(uint8_t seconds)
{
    char buf[20];

    ssd1306_Fill(Black);
    ssd1306_SetCursor(14, 0);
    ssd1306_WriteString("SMART LOCK", Font_7x10, White);
    ssd1306_SetCursor(31, 16);
    ssd1306_WriteString("APERTA", Font_11x18, White);
    sprintf(buf, "Chiude tra %ds", seconds);
    ssd1306_SetCursor(14, 44);
    ssd1306_WriteString(buf, Font_7x10, White);
    ssd1306_UpdateScreen();
}

/* ---- STATE_ALARM ---- */
void UI_ShowAlarm(void)
{
    ssd1306_Fill(Black);
    ssd1306_SetCursor(18, 0);
    ssd1306_WriteString("!! ALLARME !!", Font_7x10, White);
    ssd1306_SetCursor(22, 16);
    ssd1306_WriteString("Manomissione", Font_7x10, White);
    ssd1306_SetCursor(32, 28);
    ssd1306_WriteString("rilevata!", Font_7x10, White);
    ssd1306_SetCursor(15, 50);
    ssd1306_WriteString("USER per reset", Font_7x10, White);
    ssd1306_UpdateScreen();
}
