#include "test_framework.h"
#include "test_mlx90640.h"
#include "mlx90640_hal.h"
#include "camera.h"
#include "i2c.h"
#include <stdint.h>

#define MLX90640_ADDR  0x33   // default I2C address

extern I2C_HandleTypeDef hi2c1;

static void test_i2c_read_eeprom(void) {
	const char *name = "i2c_read_eeprom_first_word";
	TEST_BEGIN(name);

	uint16_t value = 0;
	int rc = MLX90640_I2CRead(MLX90640_ADDR, 0x2400, 1, &value);

	TEST_ASSERT(rc == 0, "MLX90640_I2CRead returned %d, HAL err=0x%lX", rc,
			HAL_I2C_GetError(&hi2c1));

	TEST_ASSERT(value != 0x0000 && value != 0xFFFF,
			"EEPROM word looks invalid: 0x%04X", value);

	TEST_PASS(name);
}

static void test_camera_get_frame(void) {
	const char *name = "camera_get_frame";
	TEST_BEGIN(name);

	static float frame[CAMERA_PIXEL_COUNT];

	camera_status_t status = Camera_GetFrame(frame, CAMERA_FRAME_TIMEOUT_MS);
	TEST_ASSERT(status == CAMERA_OK, "Camera_GetFrame returned %d", status);

	// Sanity check: sample a few pixels and verify they're plausible
	float max = Camera_GetMaxTemp(frame);

	printf("center pixel: %.2f °C\n", frame[CAMERA_PIXEL_COUNT / 2]);
	printf("max in frame: %.2f °C\n", max);

	TEST_ASSERT(max > -40.0f && max < 300.0f,
			"max temperature out of plausible range: %.2f", max);

	TEST_PASS(name);
}

void run_mlx90640_tests(void) {
	printf("\n========== MLX90640 HAL tests ==========\n");

	test_i2c_read_eeprom();
	test_camera_get_frame();

	TEST_SUMMARY();
}
