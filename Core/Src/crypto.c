#include "crypto.h"
#include "counter.h"
#include "secrets.h" /* defines LORA_SHARED_KEY[16] and DEVICE_ID */
#include "stm32h7xx_hal.h"
#include <string.h>

extern CRYP_HandleTypeDef hcryp;

int crypto_Init(void) {
	if (Counter_Init() != 0)
		return -1;

	return 0;
}

int Crypto_EncryptPacket(const uint8_t plaintext[CRYPTO_PLAINTEXT_LEN],
		uint8_t packet[CRYPTO_PACKET_LEN]) {
	// Construct nonce: device_id[4] || counter[8]
	uint32_t device_id = DEVICE_ID;
	uint64_t counter = Counter_Next();

	uint8_t *p_devid = &packet[0];
	uint8_t *p_nonce = &packet[CRYPTO_DEVICE_ID_LEN];
	uint8_t *p_cipher = &packet[CRYPTO_DEVICE_ID_LEN + CRYPTO_NONCE_LEN];
	uint8_t *p_tag = &packet[CRYPTO_DEVICE_ID_LEN + CRYPTO_NONCE_LEN
			+ CRYPTO_PLAINTEXT_LEN];

	// device_id cleartext at start
	memcpy(p_devid, &device_id, CRYPTO_DEVICE_ID_LEN);

	// nonce = device_id || counter
	memcpy(p_nonce, &device_id, 4);
	memcpy(p_nonce + 4, &counter, 8);

	// Configure CRYP for this transaction
	hcryp.Init.pKey = (uint32_t*) LORA_SHARED_KEY;
	hcryp.Init.pInitVect = (uint32_t*) p_nonce;
	hcryp.Init.Header = (uint32_t*) p_devid; /* device_id is AAD */
	hcryp.Init.HeaderSize = CRYPTO_DEVICE_ID_LEN / 4;
	if (HAL_CRYP_SetConfig(&hcryp, &hcryp.Init) != HAL_OK)
		return -1;

	if (HAL_CRYP_Encrypt(&hcryp, (uint32_t*) plaintext,
	CRYPTO_PLAINTEXT_LEN / 4, /* in WORDS */
	(uint32_t*) p_cipher,
	HAL_MAX_DELAY) != HAL_OK) {
		return -1;
	}

	if (HAL_CRYPEx_AESGCM_GenerateAuthTAG(&hcryp, (uint32_t*) p_tag,
	HAL_MAX_DELAY) != HAL_OK) {
		return -1;
	}

	return 0;
}

int Crypto_DecryptPacket(const uint8_t packet[CRYPTO_PACKET_LEN],
		uint8_t plaintext[CRYPTO_PLAINTEXT_LEN]) {
	const uint8_t *p_devid = &packet[0];
	const uint8_t *p_nonce = &packet[CRYPTO_DEVICE_ID_LEN];
	const uint8_t *p_cipher = &packet[CRYPTO_DEVICE_ID_LEN + CRYPTO_NONCE_LEN];
	const uint8_t *p_tag = &packet[CRYPTO_DEVICE_ID_LEN + CRYPTO_NONCE_LEN
			+ CRYPTO_PLAINTEXT_LEN];

	hcryp.Init.pKey = (uint32_t*) LORA_SHARED_KEY;
	hcryp.Init.pInitVect = (uint32_t*) p_nonce;
	hcryp.Init.Header = (uint32_t*) p_devid;
	hcryp.Init.HeaderSize = CRYPTO_DEVICE_ID_LEN / 4;
	if (HAL_CRYP_SetConfig(&hcryp, &hcryp.Init) != HAL_OK)
		return -1;

	if (HAL_CRYP_Decrypt(&hcryp, (uint32_t*) p_cipher,
	CRYPTO_PLAINTEXT_LEN / 4, (uint32_t*) plaintext,
	HAL_MAX_DELAY) != HAL_OK) {
		return -1;
	}

	uint8_t computed_tag[CRYPTO_TAG_LEN];
	if (HAL_CRYPEx_AESGCM_GenerateAuthTAG(&hcryp, (uint32_t*) computed_tag,
	HAL_MAX_DELAY) != HAL_OK) {
		return -1;
	}

	uint8_t diff = 0;
	for (int i = 0; i < CRYPTO_TAG_LEN; i++)
		diff |= computed_tag[i] ^ p_tag[i];
	if (diff != 0) {

		memset(plaintext, 0, CRYPTO_PLAINTEXT_LEN);
		return -1;
	}

	return 0;
}
