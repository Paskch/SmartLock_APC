/*
 * ui.c — Interfaccia OLED SSD1306 128x64.
 */

#include "ui.h"
#include "app_config.h"
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include <stdio.h>

void UI_Init(void)
{
    ssd1306_Init();
    ssd1306_Fill(Black);
    ssd1306_UpdateScreen();
}

void UI_ShowMenu(uint8_t selected_option)
{
    ssd1306_Fill(Black);

    ssd1306_SetCursor(25, 0);
    ssd1306_WriteString("SMART LOCK", Font_7x10, White);

    ssd1306_SetCursor(8, 17);
    ssd1306_WriteString(
        (selected_option == 0U) ? "> SBLOCCA" : "  SBLOCCA",
        Font_7x10,
        White
    );

    ssd1306_SetCursor(8, 31);
    ssd1306_WriteString(
        (selected_option == 1U) ? "> MODIFICA PIN" : "  MODIFICA PIN",
        Font_7x10,
        White
    );

    ssd1306_SetCursor(28, 52);
    ssd1306_WriteString("SW = CONFERMA", Font_7x10, White);

    ssd1306_UpdateScreen();
}

void UI_ShowPinEntry(
    const char *title,
    uint8_t index,
    uint8_t digit,
    uint8_t attempts_left,
    uint8_t show_attempts
)
{
    char text[22];
    uint8_t i;

    ssd1306_Fill(Black);

    ssd1306_SetCursor(8, 0);
    ssd1306_WriteString((char *)title, Font_7x10, White);

    for (i = 0U; i < 4U; i++)
    {
        uint8_t x = (uint8_t)(12U + (i * 28U));
        ssd1306_SetCursor(x, 18);

        if (i < index)
        {
            ssd1306_WriteString("*", Font_11x18, White);
        }
        else if (i == index)
        {
            char digit_text[2];
            digit_text[0] = (char)('0' + digit);
            digit_text[1] = '\0';
            ssd1306_WriteString(digit_text, Font_11x18, White);
        }
        else
        {
            ssd1306_WriteString("_", Font_11x18, White);
        }
    }

    if (index < 4U)
    {
        ssd1306_SetCursor((uint8_t)(14U + (index * 28U)), 38);
        ssd1306_WriteString("^", Font_7x10, White);
    }

    if (show_attempts)
    {
        (void)snprintf(
            text,
            sizeof(text),
            "Rimasti: %u",
            (unsigned int)attempts_left
        );
    }
    else
    {
        (void)snprintf(text, sizeof(text), "USER = RESET");
    }

    ssd1306_SetCursor(1, 52);
    ssd1306_WriteString(text, Font_7x10, White);
    ssd1306_UpdateScreen();
}

void UI_ShowWrongPin(uint8_t attempts_left)
{
    char text[20];

    ssd1306_Fill(Black);
    ssd1306_SetCursor(9, 8);
    ssd1306_WriteString("PIN ERRATO", Font_11x18, White);

    (void)snprintf(
        text,
        sizeof(text),
        "Rimasti: %u",
        (unsigned int)attempts_left
    );

    ssd1306_SetCursor(28, 40);
    ssd1306_WriteString(text, Font_7x10, White);
    ssd1306_UpdateScreen();
}

void UI_ShowLockout(uint8_t seconds)
{
    char text[12];

    ssd1306_Fill(Black);
    ssd1306_SetCursor(31, 0);
    ssd1306_WriteString("BLOCCO", Font_11x18, White);
    ssd1306_SetCursor(23, 25);
    ssd1306_WriteString("RIPROVA TRA", Font_7x10, White);

    (void)snprintf(text, sizeof(text), "%u s", (unsigned int)seconds);
    ssd1306_SetCursor(44, 42);
    ssd1306_WriteString(text, Font_11x18, White);
    ssd1306_UpdateScreen();
}

void UI_ShowPinCorrect(void)
{
    ssd1306_Fill(Black);
    ssd1306_SetCursor(25, 8);
    ssd1306_WriteString("PIN", Font_11x18, White);
    ssd1306_SetCursor(16, 30);
    ssd1306_WriteString("CORRETTO", Font_11x18, White);
    ssd1306_UpdateScreen();
}

void UI_ShowUnlocked(void)
{
    ssd1306_Fill(Black);
    ssd1306_SetCursor(31, 8);
    ssd1306_WriteString("APERTA", Font_11x18, White);
    ssd1306_SetCursor(15, 38);
    ssd1306_WriteString("USER = CHIUDI", Font_7x10, White);
    ssd1306_UpdateScreen();
}

void UI_ShowClosing(void)
{
    ssd1306_Fill(Black);
    ssd1306_SetCursor(18, 10);
    ssd1306_WriteString("CHIUSURA...", Font_11x18, White);
    ssd1306_UpdateScreen();
}

void UI_ShowRearm(void)
{
    ssd1306_Fill(Black);
    ssd1306_SetCursor(25, 8);
    ssd1306_WriteString("CHIUSA", Font_11x18, White);
#if APP_USE_REAL_LDR
    ssd1306_SetCursor(17, 38);
    ssd1306_WriteString("ATTENDO IL BUIO", Font_7x10, White);
#else
    ssd1306_SetCursor(22, 38);
    ssd1306_WriteString("RIARMO ALLARME", Font_7x10, White);
#endif
    ssd1306_UpdateScreen();
}

void UI_ShowPinMismatch(void)
{
    ssd1306_Fill(Black);
    ssd1306_SetCursor(25, 8);
    ssd1306_WriteString("PIN DIVERSI", Font_7x10, White);
    ssd1306_SetCursor(32, 36);
    ssd1306_WriteString("RIPROVA", Font_7x10, White);
    ssd1306_UpdateScreen();
}

void UI_ShowPinChanged(void)
{
    ssd1306_Fill(Black);
    ssd1306_SetCursor(25, 6);
    ssd1306_WriteString("NUOVO PIN", Font_11x18, White);
    ssd1306_SetCursor(24, 34);
    ssd1306_WriteString("SALVATO", Font_11x18, White);
    ssd1306_UpdateScreen();
}

void UI_ShowPinSaveError(void)
{
    ssd1306_Fill(Black);
    ssd1306_SetCursor(24, 6);
    ssd1306_WriteString("ERRORE", Font_11x18, White);
    ssd1306_SetCursor(18, 34);
    ssd1306_WriteString("SALVATAGGIO", Font_7x10, White);
    ssd1306_UpdateScreen();
}

void UI_ShowAlarm(void)
{
    ssd1306_Fill(Black);
    ssd1306_SetCursor(18, 0);
    ssd1306_WriteString("!! ALLARME !!", Font_7x10, White);
    ssd1306_SetCursor(22, 18);
    ssd1306_WriteString("MANOMISSIONE", Font_7x10, White);
    ssd1306_SetCursor(32, 31);
    ssd1306_WriteString("RILEVATA", Font_7x10, White);

#if APP_USER_BUTTON_TAMPER_MOCK
    ssd1306_SetCursor(15, 50);
    ssd1306_WriteString("USER = RESET", Font_7x10, White);
#else
    ssd1306_SetCursor(10, 50);
    ssd1306_WriteString("RICHIUDI SCATOLA", Font_7x10, White);
#endif

    ssd1306_UpdateScreen();
}


void UI_ShowFactoryResetCountdown(uint8_t seconds)
{
    char text[12];

    ssd1306_Fill(Black);

    ssd1306_SetCursor(28, 0);
    ssd1306_WriteString("RESET PIN", Font_11x18, White);

    ssd1306_SetCursor(5, 25);
    ssd1306_WriteString("TIENI PREMUTO SW", Font_7x10, White);

    (void)snprintf(
        text,
        sizeof(text),
        "%u s",
        (unsigned int)seconds
    );

    ssd1306_SetCursor(45, 43);
    ssd1306_WriteString(text, Font_11x18, White);

    ssd1306_UpdateScreen();
}

void UI_ShowFactoryResetDone(void)
{
    ssd1306_Fill(Black);

    ssd1306_SetCursor(17, 5);
    ssd1306_WriteString("PIN RESET", Font_11x18, White);

    ssd1306_SetCursor(15, 30);
    ssd1306_WriteString("RIPRISTINATO", Font_7x10, White);

    ssd1306_SetCursor(18, 48);
    ssd1306_WriteString("DEFAULT: 1234", Font_7x10, White);

    ssd1306_UpdateScreen();
}
