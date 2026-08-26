#ifndef SERVO_H
#define SERVO_H

#include <stdint.h>

void Servo_Init(void);
void Servo_Process(void);
void Servo_SetUs(uint16_t pulse_us);
void Servo_Open(void);
void Servo_Close(void);
void Servo_Stop(void);
uint8_t Servo_IsBusy(void);
uint8_t Servo_IsOpen(void);

#endif /* SERVO_H */
