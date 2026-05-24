#ifndef INC_CRYPTO_H_
#define INC_CRYPTO_H_

#include <stdint.h>
#include <stddef.h>

#define CRYPTO_PLAINTEXT_LEN   16
#define CRYPTO_NONCE_LEN       12
#define CRYPTO_TAG_LEN         16
#define CRYPTO_DEVICE_ID_LEN   4
#define CRYPTO_PACKET_LEN      (CRYPTO_DEVICE_ID_LEN + CRYPTO_NONCE_LEN + \
                                CRYPTO_PLAINTEXT_LEN + CRYPTO_TAG_LEN)
/* = 4 + 12 + 16 + 16 = 48 bytes on the wire */

/* On-wire layout:
 *   bytes 0-3   : device_id (cleartext)
 *   bytes 4-15  : nonce     (cleartext)
 *   bytes 16-31 : ciphertext
 *   bytes 32-47 : auth tag
 */

int Crypto_Init(void);

int Crypto_EncryptPacket(const uint8_t plaintext[CRYPTO_PLAINTEXT_LEN],
		uint8_t packet[CRYPTO_PACKET_LEN]);

int Crypto_DecryptPacket(const uint8_t packet[CRYPTO_PACKET_LEN],
		uint8_t plaintext[CRYPTO_PLAINTEXT_LEN]);

#endif /* INC_CRYPTO_H_ */
