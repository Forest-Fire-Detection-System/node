#ifndef INC_COUNTER_H_
#define INC_COUNTER_H_

#include <stdint.h>

int Counter_Init(void);

uint64_t Counter_Next(void);

// Diagnostics
uint32_t Counter_GetBootEpoch(void);
uint32_t Counter_GetInBootCount(void);

#endif
