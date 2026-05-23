#include "test_framework.h"
#include "test_air530.h"
#include "air530_hal.h"
#include "gps.h"
#include "cmsis_os.h"
#include <string.h>
#include "stm32h7xx_hal.h"

#define BYTES_WAIT_MS    3000U
#define SENTENCE_WAIT_MS 3000U
#define FIX_WAIT_MS      5000U

static void test_uart_receives_bytes(void) {
	const char *name = "uart_receives_bytes";
	TEST_BEGIN(name);

	uint32_t start = HAL_GetTick();
	bool saw_update = false;

	while ((HAL_GetTick() - start) < BYTES_WAIT_MS) {
		GPS_ProcessBytes();
		if (GPS_GetLastParseTick() != 0) {
			saw_update = true;
			break;
		}
	}

	TEST_ASSERT(saw_update,
			"no NMEA traffic detected in %lu ms — check wiring/baud rate",
			(unsigned long)BYTES_WAIT_MS);

	TEST_PASS(name);
}

static void test_nmea_parsing_basic(void) {
	const char *name = "nmea_parsing_basic";
	TEST_BEGIN(name);

	uint32_t start = HAL_GetTick();
	bool saw_sat_count = false;

	while ((HAL_GetTick() - start) < SENTENCE_WAIT_MS) {
		GPS_ProcessBytes();
		gps_snapshot_t snap;
		GPS_GetSnapshot(&snap);
		if (snap.age_ms != UINT32_MAX) {
			saw_sat_count = true;
			printf("  satellites in use: %u\n", snap.satellites_used);
			printf("  fix state: %d\n", snap.fix_state);
			break;
		}
		osDelay(100);
	}

	TEST_ASSERT(saw_sat_count,
			"no parsed NMEA in %lu ms — parser may not be wired up",
			(unsigned long)SENTENCE_WAIT_MS);

	TEST_PASS(name);
}

static void test_fix_quality_if_available(void) {
	const char *name = "fix_quality_if_available";
	TEST_BEGIN(name);

	uint32_t start = HAL_GetTick();
	gps_snapshot_t snap = { 0 };

	while ((HAL_GetTick() - start) < FIX_WAIT_MS) {
		GPS_ProcessBytes();
		GPS_GetSnapshot(&snap);
		if (snap.fix_state == GPS_FIX_VALID)
			break;
		osDelay(200);
	}

	if (snap.fix_state != GPS_FIX_VALID) {
		printf(
				"  [SKIP] no satellite fix within %lu ms (indoor / cold start?)\n",
				(unsigned long) FIX_WAIT_MS);
		TEST_PASS(name);
		return;
	}

	printf("  lat: %.6f  lon: %.6f  alt: %.1f m  sats: %u\n", snap.latitude,
			snap.longitude, snap.altitude, snap.satellites_used);

	TEST_ASSERT(snap.latitude >= -90.0f && snap.latitude <= 90.0f,
			"latitude out of range: %.6f", snap.latitude);
	TEST_ASSERT(snap.longitude >= -180.0f && snap.longitude <= 180.0f,
			"longitude out of range: %.6f", snap.longitude);
	TEST_ASSERT(snap.altitude > -500.0f && snap.altitude < 9000.0f,
			"altitude implausible: %.1f m", snap.altitude);
	TEST_ASSERT(snap.satellites_used >= 3,
			"fix reported with only %u satellites (need >= 3)",
			snap.satellites_used);

	TEST_PASS(name);
}

static void test_time_to_first_fix(void) {
	const char *name = "time_to_first_fix";
	TEST_BEGIN(name);

	uint32_t ttff = GPS_GetTimeToFirstFixMs();

	if (ttff == 0) {
		printf("  [SKIP] no fix acquired yet at test time\n");
		TEST_PASS(name);
		return;
	}

	printf("  time to first fix: %lu ms\n", (unsigned long) ttff);

	if (ttff < 5000) {
		printf("  -> hot start (CR1220 backup working)\n");
	} else if (ttff < 35000) {
		printf("  -> warm start\n");
	} else {
		printf("  -> cold start (CR1220 may be missing/dead)\n");
	}

	TEST_PASS(name);
}

void run_air530_tests(void) {
	printf("\n========== Air530 GPS tests ==========\n");

	test_uart_receives_bytes();
	test_nmea_parsing_basic();
	test_fix_quality_if_available();
	test_time_to_first_fix();

	TEST_SUMMARY();
}
