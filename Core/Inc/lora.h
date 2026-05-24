#ifndef INC_LORA_H_
#define INC_LORA_H_

typedef struct {
	uint32_t next_tx_allowed_tick;
	float duty_cycle_limit;
	uint32_t frequency_hz;
} lora_subband_t;

bool LoRa_CanTransmit(uint32_t time_on_air_ms);
int LoRa_RecordTransmission(uint32_t time_on_air_ms);

#endif /* INC_LORA_H_ */
