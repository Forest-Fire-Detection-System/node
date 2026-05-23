#ifndef INC_GPS_H_
#define INC_GPS_H_

#include <stdint.h>
#include <stdbool.h>

typedef enum {
	GPS_NO_FIX_YET = 0, GPS_FIX_VALID, GPS_FIX_STALE,
} gps_fix_state_t;

typedef struct {
	gps_fix_state_t fix_state;
	float latitude;
	float longitude;
	float altitude;
	uint8_t satellites_used;
	uint32_t age_ms;
} gps_snapshot_t;

int GPS_Init(void);

void GPS_ProcessBytes(void);

void GPS_GetSnapshot(gps_snapshot_t *out);

uint32_t GPS_GetTimeToFirstFixMs(void);

uint32_t GPS_GetLastParseTick(void);

#endif /* INC_GPS_H_ */
