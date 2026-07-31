#ifndef ENCODER_H
#define ENCODER_H
#include <stdint.h>

void Encoder_Init(void);
void Encoder_HandleEXTI(uint16_t GPIO_Pin);
int8_t Encoder_ConsumeDelta(void); // returns -1,0,1
uint8_t Encoder_ConsumeButton(void); // 1 if pressed (consumed)
uint8_t Encoder_ConsumeLongPress(void); // 1 if longpress (consumed)

#endif
