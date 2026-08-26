#ifndef ENCODER_H
#define ENCODER_H

#include <stdint.h>

void Encoder_Init(void);
void Encoder_Poll(void);          /* chiamata ogni 1 ms dal SysTick */
void Encoder_SW_EXTI(void);       /* chiamata dalla callback EXTI3  */
int8_t Encoder_GetStep(void);     /* scatti accumulati e consumati  */
uint8_t Encoder_GetButton(void);  /* pressione consumata            */
void Encoder_ClearEvents(void);

#endif /* ENCODER_H */
