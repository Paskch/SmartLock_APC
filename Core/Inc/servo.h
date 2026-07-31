#ifndef SERVO_H
#define SERVO_H
#include <stdint.h>
#include "stm32f3xx_hal.h"

void Servo_Init(void);
void Servo_SetUs(uint16_t pulse_us);
void Servo_Open(void);
void Servo_Close(void);

#endif
