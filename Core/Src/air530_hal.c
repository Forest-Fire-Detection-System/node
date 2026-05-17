#include "air530_hal.h"
#include "usart.h"
#include "FreeRTOS.h"
#include "stream_buffer.h"
#include "task.h"

#define AIR530_DMA_BUF_SIZE   512
#define AIR530_STREAM_SIZE    1024

static uint8_t s_dma_buf[AIR530_DMA_BUF_SIZE];
static StreamBufferHandle_t s_stream;
static size_t s_last_pos;

int Air530_UARTInit(void) {
	s_stream = xStreamBufferCreate(AIR530_STREAM_SIZE, 1);
	if (s_stream == NULL) {
		return -1;
	}

	s_last_pos = 0;

	if (HAL_UARTEx_ReceiveToIdle_DMA(&huart4, s_dma_buf, AIR530_DMA_BUF_SIZE)
			!= HAL_OK) {
		return -1;
	}

	__HAL_DMA_DISABLE_IT(huart4.hdmarx, DMA_IT_HT);
	return 0;
}

size_t Air530_UARTReadBytes(uint8_t *buf, size_t max_len, uint32_t timeout_ms) {
	return xStreamBufferReceive(s_stream, buf, max_len,
			pdMS_TO_TICKS(timeout_ms));
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size) {
	if (huart->Instance != UART4)
		return;

	BaseType_t hpw = pdFALSE;

	if (Size > s_last_pos) {
		xStreamBufferSendFromISR(s_stream, &s_dma_buf[s_last_pos],
				Size - s_last_pos, &hpw);
	} else if (Size < s_last_pos) {
		xStreamBufferSendFromISR(s_stream, &s_dma_buf[s_last_pos],
		AIR530_DMA_BUF_SIZE - s_last_pos, &hpw);
		if (Size > 0) {
			xStreamBufferSendFromISR(s_stream, &s_dma_buf[0], Size, &hpw);
		}
	}

	s_last_pos = (Size == AIR530_DMA_BUF_SIZE) ? 0 : Size;
	portYIELD_FROM_ISR(hpw);
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart) {
	if (huart->Instance != UART4)
		return;

	s_last_pos = 0;
	HAL_UARTEx_ReceiveToIdle_DMA(&huart4, s_dma_buf, AIR530_DMA_BUF_SIZE);
	__HAL_DMA_DISABLE_IT(huart4.hdmarx, DMA_IT_HT);
}
