#ifndef PIN_STORAGE_H
#define PIN_STORAGE_H

#include <stdint.h>

/*
 * Carica un PIN precedentemente salvato.
 * Restituisce 1 se il contenuto della Flash e' valido, altrimenti 0.
 */
uint8_t PinStorage_Load(uint8_t pin[4]);

/*
 * Salva il PIN nella pagina Flash riservata.
 * Restituisce 1 in caso di successo, altrimenti 0.
 */
uint8_t PinStorage_Save(const uint8_t pin[4]);

#endif /* PIN_STORAGE_H */
