#include "crypto.h"
#include "counter.h"
#include "secrets.h"
#include "mbedtls/gcm.h"
#include <string.h>
#include <stdio.h>

static mbedtls_gcm_context s_gcm_ctx;

int Crypto_Init(void) {
	if (Counter_Init() != 0)
		return -1;

	mbedtls_gcm_init(&s_gcm_ctx);
	int rc = mbedtls_gcm_setkey(&s_gcm_ctx, MBEDTLS_CIPHER_ID_AES,
			LORA_SHARED_KEY, 128);
	if (rc != 0)
		return -1;

	return 0;
}

int Crypto_EncryptPacket(const uint8_t plaintext[CRYPTO_PLAINTEXT_LEN],
		uint8_t packet[CRYPTO_PACKET_LEN]) {
	uint32_t device_id = DEVICE_ID;
	uint64_t counter = Counter_Next();

	uint8_t *p_devid = &packet[0];
	uint8_t *p_nonce = &packet[CRYPTO_DEVICE_ID_LEN];
	uint8_t *p_cipher = &packet[CRYPTO_DEVICE_ID_LEN + CRYPTO_NONCE_LEN];
	uint8_t *p_tag = &packet[CRYPTO_DEVICE_ID_LEN + CRYPTO_NONCE_LEN
			+ CRYPTO_PLAINTEXT_LEN];

	memcpy(p_devid, &device_id, CRYPTO_DEVICE_ID_LEN);
	memcpy(p_nonce, &device_id, 4);
	memcpy(p_nonce + 4, &counter, 8);

	int rc = mbedtls_gcm_crypt_and_tag(&s_gcm_ctx, MBEDTLS_GCM_ENCRYPT,
	CRYPTO_PLAINTEXT_LEN, p_nonce, CRYPTO_NONCE_LEN, p_devid,
			CRYPTO_DEVICE_ID_LEN, /* AAD */
			plaintext, p_cipher,
			CRYPTO_TAG_LEN, p_tag);

	return (rc == 0) ? 0 : -1;
}

int Crypto_DecryptPacket(const uint8_t packet[CRYPTO_PACKET_LEN],
		uint8_t plaintext[CRYPTO_PLAINTEXT_LEN]) {
	const uint8_t *p_devid = &packet[0];
	const uint8_t *p_nonce = &packet[CRYPTO_DEVICE_ID_LEN];
	const uint8_t *p_cipher = &packet[CRYPTO_DEVICE_ID_LEN + CRYPTO_NONCE_LEN];
	const uint8_t *p_tag = &packet[CRYPTO_DEVICE_ID_LEN + CRYPTO_NONCE_LEN
			+ CRYPTO_PLAINTEXT_LEN];

	int rc = mbedtls_gcm_auth_decrypt(&s_gcm_ctx,
	CRYPTO_PLAINTEXT_LEN, p_nonce, CRYPTO_NONCE_LEN, p_devid,
			CRYPTO_DEVICE_ID_LEN, p_tag, CRYPTO_TAG_LEN, p_cipher, plaintext);

	if (rc != 0) {
		memset(plaintext, 0, CRYPTO_PLAINTEXT_LEN);
		return -1;
	}
	return 0;
}
