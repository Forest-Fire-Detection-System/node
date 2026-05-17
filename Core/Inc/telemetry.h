#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <stdint.h>

#define TELEMETRY_STATE_NORMAL   0x00U
#define TELEMETRY_STATE_WARNING  0x01U
#define TELEMETRY_STATE_FIRE     0x02U

typedef struct __attribute__((packed)) {
    uint8_t  state;        // TELEMETRY_STATE_*
    int32_t  latitude;     // degrees * 1e7  (e.g. 40.6401200°  → 406401200)
    int32_t  longitude;    // degrees * 1e7
    uint16_t max_temp;     // °C * 100       (e.g. 37.50 °C    → 3750)
    uint8_t  battery;      // percent 0-100
    uint32_t date_time;    // Unix epoch seconds
} TelemetryData_t;

_Static_assert(sizeof(TelemetryData_t) == 16, "TelemetryData_t must be 16 bytes for LoRa packet");

#endif
