#include "gps.h"
#include "air530_hal.h"
#include "lwgps.h"
#include "cmsis_os.h"
#include "FreeRTOS.h"
#include <string.h>
#include "stm32h7xx_hal.h"
#include <stdio.h>

#define GPS_FIX_STALE_THRESHOLD_MS  5000U

extern osMutexId_t gpsMutexHandle;

static lwgps_t s_lwgps;
static uint32_t s_last_fix_tick;
static uint32_t s_last_parse_tick;
static uint32_t s_boot_tick;
static uint32_t s_first_fix_ms;
static bool s_ever_had_fix;

int GPS_Init(void) {
	if (!lwgps_init(&s_lwgps))
		return -1;

	s_boot_tick = HAL_GetTick();
	s_last_fix_tick = 0;
	s_first_fix_ms = 0;
	s_ever_had_fix = false;

	if (Air530_UARTInit() != 0)
		return -1;
	return 0;
}

void GPS_ProcessBytes(void) {
	uint8_t buf[64];
	size_t n = Air530_UARTReadBytes(buf, sizeof(buf), 1000);
	if (n == 0) {
		return;
	}

	osMutexAcquire(gpsMutexHandle, osWaitForever);
	lwgps_process(&s_lwgps, buf, n);
	s_last_parse_tick = HAL_GetTick();

	bool is_gps_ready = s_lwgps.is_valid && s_lwgps.sats_in_use >= 3
			&& (s_lwgps.latitude != 0.0f || s_lwgps.longitude != 0.0f);
	if (is_gps_ready) {
		s_last_fix_tick = s_last_parse_tick;
		if (!s_ever_had_fix) {
			s_ever_had_fix = true;
			s_first_fix_ms = s_last_fix_tick - s_boot_tick;
		}
	}
	osMutexRelease(gpsMutexHandle);
}

void GPS_GetSnapshot(gps_snapshot_t *out) {
	osMutexAcquire(gpsMutexHandle, osWaitForever);

	uint32_t now = HAL_GetTick();
	uint32_t age =
			(s_last_fix_tick == 0) ? UINT32_MAX : (now - s_last_fix_tick);

	if (!s_ever_had_fix) {
		out->fix_state = GPS_NO_FIX_YET;
	} else if (age > GPS_FIX_STALE_THRESHOLD_MS) {
		out->fix_state = GPS_FIX_STALE;
	} else {
		out->fix_state = GPS_FIX_VALID;
	}

	out->latitude = s_lwgps.latitude;
	out->longitude = s_lwgps.longitude;
	out->altitude = s_lwgps.altitude;
	out->satellites_used = s_lwgps.sats_in_use;
	out->age_ms = age;

	osMutexRelease(gpsMutexHandle);
}

uint32_t GPS_GetTimeToFirstFixMs(void) {
	osMutexAcquire(gpsMutexHandle, osWaitForever);
	uint32_t ttff = s_first_fix_ms;
	osMutexRelease(gpsMutexHandle);
	return ttff;
}

uint32_t GPS_GetLastParseTick(void) {
	osMutexAcquire(gpsMutexHandle, osWaitForever);
	uint32_t t = s_last_parse_tick;
	osMutexRelease(gpsMutexHandle);
	return t;
}
