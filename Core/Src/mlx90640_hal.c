/*
 * This is the configuration of the
 * - MLX90640_I2CInit,
 * - MLX90640_I2CFreqSet,
 * - MLX90640_I2CRead,
 * - MLX90640_I2CWrite,
 * - MLX90640_I2CGeneralReset
 * functions as instructed by the Melexis MLX90640 Library
 */
#include "mlx90640_hal.h"
#include "i2c.h"
#include "cmsis_os.h"
#include "FreeRTOS.h"

extern I2C_HandleTypeDef hi2c1;
extern osMutexId_t i2c1MutexHandle;
extern osSemaphoreId_t xCameraDMASemaphoreHandle;

void MLX90640_I2CInit(void) {
}

void MLX90640_I2CFreqSet(int freq) {
	/*
	 * Ignored, due to the dynamic frequency altercations being unnecessary in this application
	 */
}

int MLX90640_I2CRead(uint8_t slaveAddr, uint16_t startAddress,
		uint16_t nMemAddressRead, uint16_t *data) {

	int rc = 0;
	uint16_t devAddr = (slaveAddr << 1);
	uint16_t bytesToRead = nMemAddressRead * 2;

	osMutexAcquire(i2c1MutexHandle, osWaitForever);
	osSemaphoreAcquire(xCameraDMASemaphoreHandle, 0);

	// Read the data
	if (HAL_I2C_Mem_Read_DMA(&hi2c1, devAddr, startAddress,
	I2C_MEMADD_SIZE_16BIT, (uint8_t*) data, bytesToRead) != HAL_OK) {
		rc = -1;
		goto out;
	}

	// Block this task until ISR signals completion
	if (osSemaphoreAcquire(xCameraDMASemaphoreHandle, 1000) != osOK) {
		HAL_I2C_Master_Abort_IT(&hi2c1, devAddr);
		osSemaphoreAcquire(xCameraDMASemaphoreHandle, 50);
		rc = -1;
		goto out;
	}

	if (HAL_I2C_GetError(&hi2c1) != HAL_I2C_ERROR_NONE) {
		rc = -1;
		goto out;
	}

	// Byte-swap from Big-Endian to Little-Endian
	for (int i = 0; i < nMemAddressRead; i++) {
		uint8_t *pBytes = (uint8_t*) &data[i];
		uint8_t temp = pBytes[0];
		pBytes[0] = pBytes[1];
		pBytes[1] = temp;
	}

	out: osMutexRelease(i2c1MutexHandle);
	return rc;
}

int MLX90640_I2CWrite(uint8_t slaveAddr, uint16_t writeAddress, uint16_t data) {
	int rc = 0;
	uint16_t devAddr = (slaveAddr << 1);
	// Format data into Big-Endian
	uint8_t dataBuffer[2] = { (uint8_t) (data >> 8), (uint8_t) (data & 0x00FF) };

	osMutexAcquire(i2c1MutexHandle, osWaitForever);
	osSemaphoreAcquire(xCameraDMASemaphoreHandle, 0);

	if (HAL_I2C_Mem_Write_DMA(&hi2c1, devAddr, writeAddress,
	I2C_MEMADD_SIZE_16BIT, dataBuffer, 2) != HAL_OK) {
		rc = -1;
		goto out;
	}

	if (osSemaphoreAcquire(xCameraDMASemaphoreHandle, 1000) != osOK) {
		HAL_I2C_Master_Abort_IT(&hi2c1, devAddr);
		osSemaphoreAcquire(xCameraDMASemaphoreHandle, 50);
		rc = -1;
		goto out;
	}

	if (HAL_I2C_GetError(&hi2c1) != HAL_I2C_ERROR_NONE) {
		rc = -1;
		goto out;
	}

	out:

	osMutexRelease(i2c1MutexHandle);

	if (rc != 0)
		return rc;

	// Read-back the data
	uint16_t dataCheck;
	if (MLX90640_I2CRead(slaveAddr, writeAddress, 1, &dataCheck) != 0)
		return -1;

	// Verify data
	if (dataCheck != data)
		return -2;

	return 0;
}

int MLX90640_I2CGeneralReset(void) {
	int rc = 0;
	uint8_t resetCommand = 0x06;

	osMutexAcquire(i2c1MutexHandle, osWaitForever);
	if (HAL_I2C_Master_Transmit(&hi2c1, 0x00, &resetCommand, 1, 100)
			!= HAL_OK) {
		rc = -1;
	}
	osMutexRelease(i2c1MutexHandle);

	if (rc == 0)
		osDelay(20);

	return rc;
}
