#ifndef INC_AIR530_HAL_H_
#define INC_AIR530_HAL_H_

#include <stdint.h>
#include <stddef.h>
#include "FreeRTOS.h"
#include "stream_buffer.h"

int Air530_UARTInit(void);

size_t Air530_UARTReadBytes(uint8_t *buf, size_t max_len, uint32_t timeout_ms);

#endif /* INC_AIR530_HAL_H_ */
