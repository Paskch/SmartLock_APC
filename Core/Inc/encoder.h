#ifndef ENCODER_H
#define ENCODER_H

#include <stdint.h>

void    Encoder_Init(void);
void    Encoder_Poll(void);         /* call every 1 ms from SysTick */
void    Encoder_SW_EXTI(void);      /* call from EXTI3 callback     */
int8_t  Encoder_GetStep(void);      /* accumulated steps (consumed) */
uint8_t Encoder_GetButton(void);    /* 1 if pressed (consumed)      */

#endif /* ENCODER_H */
