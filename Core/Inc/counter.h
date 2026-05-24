#ifndef INC_COUNTER_H_
#define INC_COUNTER_H_

#ifndef INC_COUNTER_H_
#define INC_COUNTER_H_

#include <stdint.h>

/* Initialises counter from flash. Reads stored boot_epoch, increments it,
 * writes back. Resets in-boot counter to 0. Call once at boot, before
 * any encryption. Returns 0 on success, -1 on flash failure. */
int Counter_Init(void);

/* Atomically reads-and-increments the in-boot counter, returning the
 * 64-bit nonce value (boot_epoch[hi 32] | in_boot[lo 32]) to use NEXT.
 * Each call returns a unique value. Thread-safe. */
uint64_t Counter_Next(void);

/* For diagnostics/tests. */
uint32_t Counter_GetBootEpoch(void);
uint32_t Counter_GetInBootCount(void);

#endif

#endif /* INC_COUNTER_H_ */
