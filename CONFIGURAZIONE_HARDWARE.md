# Configurazione hardware della Smart Lock

Il progetto contiene due implementazioni hardware nello stesso codice sorgente.
Per scegliere quale usare, aprire:

`Core/Inc/app_config.h`

Deve essere attivo un solo profilo.

## Profilo Daniele

```c
#define SMART_LOCK_PROFILE_DANIELE
/* #define SMART_LOCK_PROFILE_PASQUALE */
```

Questo profilo usa:

- fotoresistore reale su PA1 / ADC1_IN2;
- servo a rotazione continua;
- buzzer attivo a due pin pilotato con livello alto;
- pulsante USER per azzerare l'inserimento del PIN e chiudere la scatola;
- spegnimento dell'allarme quando il fotoresistore rileva nuovamente il buio.

## Profilo Pasquale

```c
/* #define SMART_LOCK_PROFILE_DANIELE */
#define SMART_LOCK_PROFILE_PASQUALE
```

Questo profilo usa:

- LDR simulato come sempre al buio;
- pulsante USER, dal menu, per simulare una manomissione;
- servo posizionale;
- buzzer pilotato con onda quadra generata dal SysTick;
- seconda pressione di USER per terminare l'allarme simulato.

In entrambi i profili:

- USER azzera l'inserimento corrente del PIN senza consumare tentativi;
- USER chiude la cassaforte quando e' aperta;
- il PIN iniziale e' `1234`;
- il nuovo PIN viene salvato nell'ultima pagina Flash;
- dopo tre errori il sistema resta bloccato per 20 secondi.

## Memoria Flash riservata

Il linker script `STM32F303VCTX_FLASH.ld` usa 254 KiB per il firmware invece di
256 KiB. Gli ultimi 2 KiB, a partire da `0x0803F800`, sono riservati al PIN.
Non riportare la lunghezza della regione FLASH a 256 KiB senza spostare o
rimuovere il modulo `pin_storage.c`.
