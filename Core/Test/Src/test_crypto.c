#include "test_framework.h"
#include "test_crypto.h"
#include "crypto.h"
#include "counter.h"
#include <string.h>
#include <stdio.h>

static void test_encrypt_decrypt_roundtrip(void) {
	const char *name = "encrypt_decrypt_roundtrip";
	TEST_BEGIN(name);

	uint8_t plaintext[CRYPTO_PLAINTEXT_LEN] __attribute__((aligned(4))) = {
			0x00, /* state: Normal */
			0x42, 0x9C, 0x40, 0x12, /* lat */
			0xC1, 0x80, 0x00, 0x00, /* lon */
			0x0B, 0xB8, /* max_temp */
			0x64, /* battery */
			0x12, 0x34, 0x56, 0x78 /* date_time */
	};

	uint8_t packet[CRYPTO_PACKET_LEN] __attribute__((aligned(4)));
	int rc = Crypto_EncryptPacket(plaintext, packet);
	TEST_ASSERT(rc == 0, "encrypt failed: %d", rc);

	uint8_t recovered[CRYPTO_PLAINTEXT_LEN] __attribute__((aligned(4)));
	rc = Crypto_DecryptPacket(packet, recovered);
	TEST_ASSERT(rc == 0, "decrypt failed: %d", rc);

	TEST_ASSERT(memcmp(plaintext, recovered, CRYPTO_PLAINTEXT_LEN) == 0,
			"decrypted plaintext doesn't match original");

	TEST_PASS(name);
}

static void test_tamper_detection(void) {
	const char *name = "tamper_detection";
	TEST_BEGIN(name);

	uint8_t plaintext[CRYPTO_PLAINTEXT_LEN] __attribute__((aligned(4))) = {
			0x00, /* state: Normal */
			0x42, 0x9C, 0x40, 0x12, /* lat */
			0xC1, 0x80, 0x00, 0x00, /* lon */
			0x0B, 0xB8, /* max_temp */
			0x64, /* battery */
			0x12, 0x34, 0x56, 0x78 /* date_time */
	};

	uint8_t packet[CRYPTO_PACKET_LEN];
	Crypto_EncryptPacket(plaintext, packet);

	packet[20] ^= 0x01;

	uint8_t recovered[CRYPTO_PLAINTEXT_LEN];
	int rc = Crypto_DecryptPacket(packet, recovered);
	TEST_ASSERT(rc != 0,
			"decrypt accepted tampered packet — GCM tag check broken");

	TEST_PASS(name);
}

static void test_counter_monotonic(void) {
	const char *name = "counter_monotonic";
	TEST_BEGIN(name);

	uint64_t a = Counter_Next();
	uint64_t b = Counter_Next();
	uint64_t c = Counter_Next();

	TEST_ASSERT(b > a, "counter not monotonic (a=%llu b=%llu)",
			(unsigned long long )a, (unsigned long long )b);
	TEST_ASSERT(c > b, "counter not monotonic (b=%llu c=%llu)",
			(unsigned long long )b, (unsigned long long )c);

	printf("  boot_epoch: %lu, in_boot now: %lu\n",
			(unsigned long) Counter_GetBootEpoch(),
			(unsigned long) Counter_GetInBootCount());

	TEST_PASS(name);
}

static void test_nonce_changes_per_packet(void) {
	const char *name = "nonce_changes_per_packet";
	TEST_BEGIN(name);

	uint8_t plaintext[CRYPTO_PLAINTEXT_LEN] = { 0 };
	uint8_t p1[CRYPTO_PACKET_LEN], p2[CRYPTO_PACKET_LEN];

	Crypto_EncryptPacket(plaintext, p1);
	Crypto_EncryptPacket(plaintext, p2);

	TEST_ASSERT(memcmp(&p1[4], &p2[4], CRYPTO_NONCE_LEN) != 0,
			"two packets used the same nonce — counter is broken");
	TEST_ASSERT(memcmp(&p1[16], &p2[16], CRYPTO_PLAINTEXT_LEN) != 0,
			"ciphertexts identical despite different nonces");

	TEST_PASS(name);
}

void run_crypto_tests(void) {
	printf("\n========== Crypto module tests ==========\n");
	test_counter_monotonic();
	test_encrypt_decrypt_roundtrip();
	test_tamper_detection();
	test_nonce_changes_per_packet();
	TEST_SUMMARY();
}
