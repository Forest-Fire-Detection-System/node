#include "counter.h"
#include "stm32h7xx_hal.h"
#include "cmsis_os.h"
#include <string.h>

#define COUNTER_FLASH_ADDR      0x081E0000U
#define COUNTER_FLASH_SECTOR    FLASH_SECTOR_7
#define COUNTER_FLASH_BANK      FLASH_BANK_2
#define COUNTER_MAGIC           0xC0FFEE42U

typedef struct __attribute__((aligned(16))) {
	uint32_t magic;
	uint32_t boot_epoch;
	uint32_t reserved[2];
} counter_flash_t;

extern osMutexId_t counterMutexHandle; /* add in CubeMX */

static uint32_t s_boot_epoch;
static uint32_t s_in_boot_count;

static int counter_write_flash(uint32_t new_epoch) {
	HAL_FLASH_Unlock();

	FLASH_EraseInitTypeDef erase = { .TypeErase = FLASH_TYPEERASE_SECTORS,
			.Banks = COUNTER_FLASH_BANK, .Sector = COUNTER_FLASH_SECTOR,
			.NbSectors = 1, .VoltageRange = FLASH_VOLTAGE_RANGE_3, };
	uint32_t sector_error = 0;
	if (HAL_FLASHEx_Erase(&erase, &sector_error) != HAL_OK) {
		HAL_FLASH_Lock();
		return -1;
	}

	counter_flash_t rec = { 0 };
	rec.magic = COUNTER_MAGIC;
	rec.boot_epoch = new_epoch;

	if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_FLASHWORD,
	COUNTER_FLASH_ADDR, (uint32_t) &rec) != HAL_OK) {
		HAL_FLASH_Lock();
		return -1;
	}

	HAL_FLASH_Lock();
	return 0;
}

int Counter_Init(void) {
	const counter_flash_t *stored = (const counter_flash_t*) COUNTER_FLASH_ADDR;

	if (stored->magic != COUNTER_MAGIC) {
		s_boot_epoch = 1;

	} else {
		s_boot_epoch = stored->boot_epoch + 1;
		if (s_boot_epoch == 0) {
			return -1;
		}
	}

	if (counter_write_flash(s_boot_epoch) != 0)
		return -1;

	s_in_boot_count = 0;
	return 0;
}

uint64_t Counter_Next(void) {
	osMutexAcquire(counterMutexHandle, osWaitForever);
	uint32_t in_boot = ++s_in_boot_count;
	osMutexRelease(counterMutexHandle);

	return ((uint64_t) s_boot_epoch << 32) | (uint64_t) in_boot;
}

uint32_t Counter_GetBootEpoch(void) {
	return s_boot_epoch;
}
uint32_t Counter_GetInBootCount(void) {
	return s_in_boot_count;
}
