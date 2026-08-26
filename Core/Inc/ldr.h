#ifndef LDR_H
#define LDR_H

#include <stdint.h>

void LDR_Init(void);
uint16_t LDR_Read(void);
uint16_t LDR_Calibrate(void);

#endif /* LDR_H */
