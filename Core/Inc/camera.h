#ifndef INC_CAMERA_H_
#define INC_CAMERA_H_

#include <stdbool.h>
#include <stdint.h>

#define CAMERA_PIXEL_COUNT 		768
#define CAMERA_FRAME_TIMEOUT_MS	500U

typedef enum {
	CAMERA_OK			  = 0,
	CAMERA_ERR_I2C		  = -1,
	CAMERA_ERR_TIMEOUT	  = -2,
	CAMERA_ERR_BAD_PARAMS = -3,
} camera_status_t;


camera_status_t Camera_Init(void);

camera_status_t Camera_GetFrame(float frame_celsius[CAMERA_PIXEL_COUNT], uint32_t timeout_ms);

float Camera_GetMaxTemp(const float frame_celsius[CAMERA_PIXEL_COUNT]);

#endif /* INC_CAMERA_H_ */
