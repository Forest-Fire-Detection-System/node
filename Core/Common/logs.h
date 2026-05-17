#ifndef COMMON_LOGS_H_
#define COMMON_LOGS_H_

#include "colours.h"
#include <stdio.h>

#define LOG_STATUS(color, fmt, ...) \
    printf(ANSI_BOLD color "[ STATUS ] " fmt ANSI_RESET "\n", ##__VA_ARGS__)

#define LOG_CAMERA_TEMP(color, label, temp_f) \
    printf(ANSI_BOLD color "[ " label " ] Temperature: %.2f °C" ANSI_RESET "\n", (temp_f))

#define LOG_FAILURE(fmt) \
	printf(ANSI_RED "[ FAIL ] " fmt ANSI_RESET "\n")

#endif /* COMMON_LOGS_H_ */
