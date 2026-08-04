#ifndef LDR_H
#define LDR_H

#include <stdint.h>

/*
 * LDR module — currently MOCKED.
 * The tamper detection is simulated via the USER button (PA0).
 * Uncomment the ADC code in ldr.c when the physical resistor
 * divider on PA1 is connected.
 */

void     LDR_Init(void);
uint16_t LDR_Read(void);
uint16_t LDR_Calibrate(void);

#endif /* LDR_H */
