/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * File Name          : freertos.c
 * Description        : Code for freertos applications
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2026 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "FreeRTOS.h"
#include "cmsis_os2.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "telemetry.h"
#include "test_mlx90640.h"
#include "test_air530.h"
#include "test_crypto.h"
#include "colours.h"
#include "logs.h"
#include "camera.h"
#include "gps.h"
#include "air530_hal.h"
#include "crypto.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define EVT_CAMERA_INIT_DONE  (1u << 0)
#define EVT_GPS_INIT_DONE     (1u << 1)
#define EVT_LORA_INIT_DONE    (1u << 2)
#define EVT_TESTS_DONE        (1u << 3)

#define EVT_ALL_SENSORS_READY (EVT_CAMERA_INIT_DONE | EVT_GPS_INIT_DONE)

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for vCameraTask */
osThreadId_t vCameraTaskHandle;
const osThreadAttr_t vCameraTask_attributes = {
  .name = "vCameraTask",
  .stack_size = 8192 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for vGPSTask */
osThreadId_t vGPSTaskHandle;
const osThreadAttr_t vGPSTask_attributes = {
  .name = "vGPSTask",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityHigh,
};
/* Definitions for vLoRaTask */
osThreadId_t vLoRaTaskHandle;
const osThreadAttr_t vLoRaTask_attributes = {
  .name = "vLoRaTask",
  .stack_size = 1024 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for testTask */
osThreadId_t testTaskHandle;
const osThreadAttr_t testTask_attributes = {
  .name = "testTask",
  .stack_size = 2048 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for TelemetryQueue */
osMessageQueueId_t TelemetryQueueHandle;
const osMessageQueueAttr_t TelemetryQueue_attributes = {
  .name = "TelemetryQueue"
};
/* Definitions for i2c1Mutex */
osMutexId_t i2c1MutexHandle;
const osMutexAttr_t i2c1Mutex_attributes = {
  .name = "i2c1Mutex"
};
/* Definitions for gpsMutex */
osMutexId_t gpsMutexHandle;
const osMutexAttr_t gpsMutex_attributes = {
  .name = "gpsMutex"
};
/* Definitions for counterMutex */
osMutexId_t counterMutexHandle;
const osMutexAttr_t counterMutex_attributes = {
  .name = "counterMutex"
};
/* Definitions for xCameraDMASemaphore */
osSemaphoreId_t xCameraDMASemaphoreHandle;
const osSemaphoreAttr_t xCameraDMASemaphore_attributes = {
  .name = "xCameraDMASemaphore"
};
/* Definitions for bootEvents */
osEventFlagsId_t bootEventsHandle;
const osEventFlagsAttr_t bootEvents_attributes = {
  .name = "bootEvents"
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);
void StartCameraTask(void *argument);
void StartGPSTask(void *argument);
void StartLoRaTask(void *argument);
void StartTestTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/* Hook prototypes */
void vApplicationStackOverflowHook(xTaskHandle xTask, char *pcTaskName);

/* USER CODE BEGIN 4 */
void vApplicationStackOverflowHook(xTaskHandle xTask, char *pcTaskName) {
	/* Run time stack overflow checking is performed if
	 configCHECK_FOR_STACK_OVERFLOW is defined to 1 or 2. This hook function is
	 called if a stack overflow is detected. */
	(void) xTask;
	(void) pcTaskName;
	while (1) {
	}
}
/* USER CODE END 4 */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */
  /* Create the mutex(es) */
  /* creation of i2c1Mutex */
  i2c1MutexHandle = osMutexNew(&i2c1Mutex_attributes);

  /* creation of gpsMutex */
  gpsMutexHandle = osMutexNew(&gpsMutex_attributes);

  /* creation of counterMutex */
  counterMutexHandle = osMutexNew(&counterMutex_attributes);

  /* USER CODE BEGIN RTOS_MUTEX */
	/* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* Create the semaphores(s) */
  /* creation of xCameraDMASemaphore */
  xCameraDMASemaphoreHandle = osSemaphoreNew(1, 0, &xCameraDMASemaphore_attributes);

  /* USER CODE BEGIN RTOS_SEMAPHORES */
	/* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
	/* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of TelemetryQueue */
  TelemetryQueueHandle = osMessageQueueNew (8, sizeof(TelemetryData_t), &TelemetryQueue_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
	/* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of vCameraTask */
  vCameraTaskHandle = osThreadNew(StartCameraTask, NULL, &vCameraTask_attributes);

  /* creation of vGPSTask */
  vGPSTaskHandle = osThreadNew(StartGPSTask, NULL, &vGPSTask_attributes);

  /* creation of vLoRaTask */
  vLoRaTaskHandle = osThreadNew(StartLoRaTask, NULL, &vLoRaTask_attributes);

  /* creation of testTask */
  testTaskHandle = osThreadNew(StartTestTask, NULL, &testTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
	/* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* creation of bootEvents */
  bootEventsHandle = osEventFlagsNew(&bootEvents_attributes);

  /* USER CODE BEGIN RTOS_EVENTS */
	/* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
 * @brief  defaultTask is required to be here. Hence it is used as
 * task of secondary importance. Specifically, it is used to just blink
 * the User LD3 to confirm life in the MCU
 * @param  argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
	/* Infinite loop */
	for (;;) {
		HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_14);
		osDelay(500);
	}
  /* USER CODE END StartDefaultTask */
}

/* USER CODE BEGIN Header_StartCameraTask */
/**
 * @brief Function implementing the vCameraTask thread.
 * @param argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartCameraTask */
void StartCameraTask(void *argument)
{
  /* USER CODE BEGIN StartCameraTask */
	if (Camera_Init() != CAMERA_OK) {
		LOG_STATUS(ANSI_RED, "Camera initialization failed in vCameraTask");
		osEventFlagsSet(bootEventsHandle, EVT_CAMERA_INIT_DONE);
		vTaskDelete(NULL);
		for (;;) { /* Safety loop for vTaskDelete */
		}
	}
	LOG_STATUS(ANSI_GREEN, "Camera OK");

	osEventFlagsSet(bootEventsHandle, EVT_CAMERA_INIT_DONE);

	static float frame[CAMERA_PIXEL_COUNT];

	osEventFlagsWait(bootEventsHandle, EVT_TESTS_DONE, osFlagsWaitAny,
	osWaitForever);
	/* Infinite loop */

	for (;;) {
		if (Camera_GetFrame(frame, CAMERA_FRAME_TIMEOUT_MS) != CAMERA_OK) {
			LOG_FAILURE("Camera did not get a good frame");
			osDelay(100);
			continue;
		}

		float max = Camera_GetMaxTemp(frame);

		if (max >= 90.0f) {
			LOG_CAMERA_TEMP(ANSI_RED, "SERIOUS", max);
		} else if (max >= 50.0f) {
			LOG_CAMERA_TEMP(ANSI_YELLOW, "WARNING", max);
		}
	}
  /* USER CODE END StartCameraTask */
}

/* USER CODE BEGIN Header_StartGPSTask */
/**
 * @brief Function implementing the vGPSTask thread.
 * @param argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartGPSTask */
void StartGPSTask(void *argument)
{
  /* USER CODE BEGIN StartGPSTask */
	if (GPS_Init() != 0) {
		LOG_STATUS(ANSI_RED, "GPS initialization failed");
		osEventFlagsSet(bootEventsHandle, EVT_GPS_INIT_DONE);
		vTaskDelete(NULL);
		for (;;) {
		}
	}
	LOG_STATUS(ANSI_GREEN, "GPS OK");
	osEventFlagsSet(bootEventsHandle, EVT_GPS_INIT_DONE);
	osEventFlagsWait(bootEventsHandle, EVT_TESTS_DONE, osFlagsWaitAny,
	osWaitForever);

	bool announced_ttff = false;
	/* Infinite loop */
	for (;;) {
		GPS_ProcessBytes();

		/* Announce first fix once */
		if (!announced_ttff) {
			uint32_t ttff = GPS_GetTimeToFirstFixMs();
			if (ttff != 0) {
				LOG_STATUS(ANSI_GREEN, "GPS first fix: %lu ms",
						(unsigned long )ttff);
				announced_ttff = true;
			}
		}
	}

  /* USER CODE END StartGPSTask */
}

/* USER CODE BEGIN Header_StartLoRaTask */
/**
 * @brief Function implementing the vLoRaTask thread.
 * @param argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartLoRaTask */
void StartLoRaTask(void *argument)
{
  /* USER CODE BEGIN StartLoRaTask */

	/* Infinite loop */
	for (;;) {
		osDelay(1);
	}
  /* USER CODE END StartLoRaTask */
}

/* USER CODE BEGIN Header_StartTestTask */
/**
 * @brief Function implementing the testTask thread.
 * @param argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartTestTask */
void StartTestTask(void *argument)
{
  /* USER CODE BEGIN StartTestTask */
	/* Infinite loop */
	osEventFlagsWait(bootEventsHandle, EVT_ALL_SENSORS_READY, osFlagsWaitAll,
	osWaitForever);

	run_mlx90640_tests();
	run_air530_tests();
	run_crypto_tests();

	osEventFlagsSet(bootEventsHandle, EVT_TESTS_DONE);
	vTaskDelete(NULL);

	for (;;) {
	}
  /* USER CODE END StartTestTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

