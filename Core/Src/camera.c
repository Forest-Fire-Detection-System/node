#include "camera.h"
#include "MLX90640_API.h"
#include "mlx90640_hal.h"
#include "cmsis_os.h"
#include "colours.h"
#include "logs.h"

// =============================================================
// MLX90640 configuration
// =============================================================

//	I2C Slave Address
//	0x33 is the default
#define MLX90640_SLAVE_ADDR			0x33U

//	Resolution
//	0x00 = 16-bit
//	0x01 = 17-bit
//  0x02 = 18-bit
//  0x03 = 19-bit
#define MLX90640_RESOLUTION_CODE	0x03U

//	Refresh Rate
//  0x00 = 0.5 Hz
//  0x01 = 1 Hz
//  0x02 = 2 Hz
//  0x03 = 4 Hz
//	0x04 = 8 Hz
//	0x05 = 16 Hz
//	0x06 = 32 Hz
//	0x07 = 64 Hz
#define MLX90640_REFRESH_RATE_CODE  0x03U

//	Emissivity of the target surface, 0.0 – 1.0
#define MLX90640_EMISSIVITY			0.95f

// =============================================================
// Driver state
// =============================================================

static paramsMLX90640 s_params;
static bool s_initialized = false;

// =============================================================
// API
// =============================================================

camera_status_t Camera_Init(void) {
	uint16_t eeprom[832];
	int rc = 0;

	// Wait for the camera to get ready
	for (int attempt = 0; attempt < 5; attempt++) {
		rc = MLX90640_DumpEE(MLX90640_SLAVE_ADDR, eeprom);
		if (rc == 0)
			break;
		osDelay(50);
	}
	if (rc != 0) {
		LOG_STATUS(ANSI_RED, "DumpEE failed: %d", rc);
		return CAMERA_ERR_I2C;
	}

	rc = MLX90640_ExtractParameters(eeprom, &s_params);
	if (rc != 0) {
		LOG_STATUS(ANSI_RED, "ExtractParameters failed: %d", rc);
		return CAMERA_ERR_BAD_PARAMS;
	}

	rc = MLX90640_SetResolution(MLX90640_SLAVE_ADDR, MLX90640_RESOLUTION_CODE);
	if (rc != 0)
		return CAMERA_ERR_I2C;

	rc = MLX90640_SetRefreshRate(MLX90640_SLAVE_ADDR,
	MLX90640_REFRESH_RATE_CODE);
	if (rc != 0)
		return CAMERA_ERR_I2C;

	rc = MLX90640_SetChessMode(MLX90640_SLAVE_ADDR);
	if (rc != 0)
		return CAMERA_ERR_I2C;

	s_initialized = true;
	return CAMERA_OK;
}

camera_status_t Camera_GetFrame(float frame_celsius[CAMERA_PIXEL_COUNT],
		uint32_t timeout_ms) {
	if (!s_initialized)
		return CAMERA_ERR_BAD_PARAMS;

	uint16_t frame_raw[834];

	uint32_t deadline = osKernelGetTickCount() + timeout_ms;

	for (int subpage = 0; subpage < 2; subpage++) {
		if (osKernelGetTickCount() >= deadline)
			return CAMERA_ERR_TIMEOUT;

		int rc = MLX90640_GetFrameData(MLX90640_SLAVE_ADDR, frame_raw);
		if (rc < 0)
			return CAMERA_ERR_I2C;
	}

	float ta = MLX90640_GetTa(frame_raw, &s_params);
	float tr = ta - 8.0f;

	MLX90640_CalculateTo(frame_raw, &s_params, MLX90640_EMISSIVITY, tr,
			frame_celsius);
	MLX90640_BadPixelsCorrection(s_params.brokenPixels, frame_celsius, 1,
			&s_params);
	MLX90640_BadPixelsCorrection(s_params.outlierPixels, frame_celsius, 1,
			&s_params);

	return CAMERA_OK;
}

float Camera_GetMaxTemp(const float frame_celsius[CAMERA_PIXEL_COUNT]) {
	float max = frame_celsius[0];

	for (uint16_t i = 1; i < CAMERA_PIXEL_COUNT; i++) {
		if (frame_celsius[i] > max) {
			max = frame_celsius[i];
		}
	}

	return max;
}
