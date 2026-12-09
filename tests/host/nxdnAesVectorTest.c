// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "dmr/ambe/ambeFec.h"
#include "dmr/dmrAes.h"

enum {
	FRAMES_PER_SESSION = 8,
	SLOTS_PER_FRAME = 4,
	SLOTS_PER_SESSION = FRAMES_PER_SESSION * SLOTS_PER_FRAME,
	OFB_BLOCK_BYTES = 16,
	STREAM_BYTES = (SLOTS_PER_SESSION * AMBE_PARAM_BITS + 7) / 8,
};

// NXDN TS 1-D v1.3 §7.2.1.3, the AES-256 EHR 1031 Hz tone example.
static const uint8_t key[32] = {
	0xab, 0xcd, 0xef, 0x01, 0x23, 0x45, 0x67, 0x89,
	0xcd, 0xef, 0x01, 0x23, 0x45, 0x67, 0x89, 0xab,
	0xef, 0x01, 0x23, 0x45, 0x67, 0x89, 0xab, 0xcd,
	0x01, 0x23, 0x45, 0x67, 0x89, 0xab, 0xcd, 0xef,
};
static const uint8_t tone[] = { 0xfe, 0xe2, 0x12, 0x12, 0x12, 0x10, 0x00 };
static const uint8_t encrypted_voice[][AMBE_FRAME_BYTES] = {
	{ 0xbd, 0x45, 0x03, 0xbd, 0xc7, 0xf1, 0x87, 0xaf, 0x31 },
	{ 0x72, 0xff, 0xc7, 0x50, 0x6d, 0xb5, 0x83, 0x30, 0xd0 },
	{ 0x5c, 0x0b, 0xc6, 0xf1, 0x47, 0x1d, 0xde, 0x57, 0x2b },
	{ 0x17, 0xd7, 0x20, 0x2a, 0xf5, 0xea, 0x34, 0x24, 0x72 },
	{ 0x4a, 0xef, 0x65, 0x28, 0xda, 0x81, 0x45, 0xe9, 0xbd },
	{ 0x91, 0x6d, 0x09, 0xec, 0x70, 0xc2, 0xd7, 0xe5, 0xfc },
	{ 0x15, 0xa2, 0x5d, 0x96, 0x8f, 0xd1, 0xa7, 0xf1, 0x4e },
	{ 0xdb, 0x6e, 0x47, 0x16, 0x55, 0xbb, 0xa9, 0x35, 0x02 },
	{ 0x65, 0x79, 0x29, 0x67, 0x63, 0xdc, 0xf3, 0xf8, 0xcd },
	{ 0x4e, 0x97, 0xe1, 0xab, 0x77, 0xb9, 0xc8, 0xe5, 0xc8 },
	{ 0xa1, 0x39, 0x0c, 0x28, 0x56, 0x95, 0xdb, 0x36, 0x67 },
	{ 0xbb, 0xae, 0x0d, 0x4f, 0x69, 0xa2, 0xfc, 0x8a, 0xff },
	{ 0x2d, 0x60, 0x70, 0x1d, 0xf1, 0x71, 0xc7, 0x35, 0xb7 },
	{ 0xf4, 0x0e, 0x8f, 0xb1, 0xbb, 0x3f, 0x9a, 0x55, 0x8d },
	{ 0x74, 0x85, 0x75, 0x1f, 0xe4, 0x84, 0xa6, 0x53, 0xbb },
	{ 0x64, 0x4e, 0x70, 0x5b, 0x91, 0x6a, 0x31, 0x0b, 0xcf },
	{ 0x50, 0xdd, 0x37, 0xb4, 0x0c, 0x5e, 0xbd, 0x36, 0x38 },
	{ 0x6c, 0xb7, 0xc1, 0x8b, 0x17, 0x9d, 0xb8, 0xf2, 0xcb },
	{ 0x49, 0x24, 0x5f, 0xce, 0xb8, 0xd0, 0x50, 0x73, 0x5f },
	{ 0x7e, 0x2d, 0x9f, 0x89, 0xa6, 0xed, 0x1f, 0xa2, 0x5f },
	{ 0xe8, 0x94, 0xc5, 0x3a, 0x4d, 0x7b, 0x5a, 0xfb, 0xbf },
	{ 0x2c, 0xb7, 0xa7, 0xb4, 0xb8, 0x27, 0xb6, 0xbd, 0x42 },
	{ 0xd1, 0xf4, 0x38, 0xbc, 0x58, 0xb9, 0x30, 0x43, 0x2b },
	{ 0x66, 0x4a, 0x0b, 0x01, 0x55, 0xcb, 0xe7, 0x8b, 0xbc },
	{ 0xc6, 0x83, 0xc9, 0xba, 0xe6, 0x00, 0x2f, 0x0d, 0x04 },
	{ 0xe8, 0xd8, 0xd9, 0xac, 0xda, 0x07, 0xad, 0xe7, 0x22 },
	{ 0x79, 0xb5, 0xe8, 0x7d, 0x9e, 0x41, 0x41, 0x8c, 0x13 },
	{ 0xe2, 0x20, 0xf3, 0xe2, 0x71, 0x31, 0x90, 0x7c, 0x6b },
	{ 0x29, 0x48, 0xd6, 0xc1, 0xc2, 0xef, 0xa2, 0x30, 0xc0 },
	{ 0x73, 0xb3, 0xd3, 0xbc, 0xfa, 0x3e, 0x3b, 0xb0, 0xc7 },
	{ 0x00, 0xd7, 0x8e, 0x91, 0x16, 0x0f, 0xd8, 0xfa, 0x75 },
	{ 0x0f, 0xa9, 0xa6, 0xe8, 0xd5, 0x16, 0x0d, 0x1f, 0x3c },
};

// The successive 128-bit outputs in §7.2.3 overlap by 64 bits.
static const uint64_t iv_halves[] = {
	UINT64_C(0xabcdef1234567890), UINT64_C(0x8b8ddeeb890f4cf1),
	UINT64_C(0xc83ab2073a8d80e8), UINT64_C(0x6c4663af3d39244b),
	UINT64_C(0x00a5754c8ac49e3f), UINT64_C(0x81c55d6ea55913c7),
	UINT64_C(0xc5522ba39d354f27), UINT64_C(0xc8065031eaf69931),
	UINT64_C(0x03c240ec1877d693),
};

static void put_be64(uint8_t out[8], uint64_t word)
{
	for (unsigned i = 0; i < 8; i++)
		out[i] = (uint8_t)(word >> (56 - 8 * i));
}

// Host reference for TS 1-D Figure 5.3-5. The radio call engine does not use this helper.
static uint64_t reference_iv(uint64_t seed, uint8_t iv[OFB_BLOCK_BYTES])
{
	uint64_t next = seed;

	for (unsigned i = 0; i < 64; i++) {
		uint64_t feedback = (next >> 63) ^ (next >> 61) ^ (next >> 45) ^
				    (next >> 37) ^ (next >> 26) ^ (next >> 14);
		next = (next << 1) | (feedback & 1u);
	}
	put_be64(iv, seed);
	put_be64(iv + 8, next);
	return next;
}

static bool test_iv(void)
{
	uint64_t seed = iv_halves[0];

	for (unsigned session = 0; session + 1 < sizeof iv_halves / sizeof iv_halves[0]; session++) {
		uint8_t iv[OFB_BLOCK_BYTES], expected[OFB_BLOCK_BYTES];

		seed = reference_iv(seed, iv);
		put_be64(expected, iv_halves[session]);
		put_be64(expected + 8, iv_halves[session + 1]);
		if (seed != iv_halves[session + 1] || memcmp(iv, expected, sizeof iv)) {
			fprintf(stderr, "IV mismatch in session %u\n", session + 1);
			return false;
		}
	}
	return true;
}

static uint8_t bit_at(const uint8_t *bytes, unsigned bit)
{
	return (uint8_t)((bytes[bit / 8] >> (7 - bit % 8)) & 1u);
}

static void reference_keystream(const aes256_ctx_t *aes, uint8_t stream[STREAM_BYTES])
{
	uint8_t block[OFB_BLOCK_BYTES];

	reference_iv(iv_halves[0], block);
	// TS 1-D Figure 5.3-4 and the voice vector use the first encryption for feedback only.
	aes256Encrypt(aes, block, block);
	for (unsigned offset = 0; offset < STREAM_BYTES; offset += sizeof block) {
		unsigned remaining = STREAM_BYTES - offset;

		aes256Encrypt(aes, block, block);
		memcpy(stream + offset, block, remaining < sizeof block ? remaining : sizeof block);
	}
}

static bool test_udch(const uint8_t stream[STREAM_BYTES])
{
	// TS 1-D §7.2.2.3 uses the same key and starting IV as the EHR fixture.
	static const uint8_t user_data[] = "ABCDEFGHIJKLMNOPQRST";
	static const uint8_t expected[] = {
		0x7c, 0x06, 0xfe, 0x6b, 0xf9, 0xbd, 0xa4, 0x0e, 0x9a, 0xdb,
		0xf4, 0x32, 0xe4, 0x71, 0xe7, 0x1f, 0x1c, 0x6b, 0xe8, 0xbf,
	};

	// The 20-octet user-data field crosses the 16-octet OFB block boundary.
	for (unsigned i = 0; i < sizeof expected; i++) {
		if ((user_data[i] ^ stream[i]) != expected[i]) {
			fprintf(stderr, "UDCH AES vector mismatch at octet %u\n", i + 2);
			return false;
		}
	}
	return true;
}

static bool test_ehr(const uint8_t stream[STREAM_BYTES], bool rate9600)
{
	unsigned position = 0;

	for (unsigned frame = 0; frame < FRAMES_PER_SESSION; frame++) {
		// TS 1-D §5.4.4.2: skip the OFB positions replaced by FACCH1.
		if (rate9600 && (frame & 1u)) {
			position += SLOTS_PER_FRAME * AMBE_PARAM_BITS;
			continue;
		}
		for (unsigned slot = 0; slot < SLOTS_PER_FRAME; slot++) {
			uint8_t bits[AMBE_PARAM_BITS], encoded[AMBE_FRAME_BYTES];
			ambe_fec_result_t fec;

			for (unsigned i = 0; i < AMBE_PARAM_BITS; i++)
				bits[i] = bit_at(tone, i) ^ bit_at(stream, position + i);
			ambeFecEncode(bits, encoded);
			const uint8_t *expected = encrypted_voice[frame * SLOTS_PER_FRAME + slot];
			if (memcmp(encoded, expected, sizeof encoded)) {
				fprintf(stderr, "%u EHR TX vector mismatch at frame %u slot %u\n",
					rate9600 ? 9600 : 4800, frame + 1, slot + 1);
				return false;
			}

			// Exercise RX on the published ciphertext with a correctable on-air bit error.
			memcpy(encoded, expected, sizeof encoded);
			encoded[0] ^= 0x80;
			ambeFecDecode(encoded, bits, &fec);
			if (fec.c0_failed)
				return false;
			for (unsigned i = 0; i < AMBE_PARAM_BITS; i++) {
				if ((bits[i] ^ bit_at(stream, position + i)) != bit_at(tone, i)) {
					fprintf(stderr, "%u EHR RX vector mismatch at frame %u slot %u bit %u\n",
						rate9600 ? 9600 : 4800, frame + 1, slot + 1, i);
					return false;
				}
			}
			position += AMBE_PARAM_BITS;
		}
	}
	return position == SLOTS_PER_SESSION * AMBE_PARAM_BITS;
}

int main(void)
{
	aes256_ctx_t aes;
	uint8_t stream[STREAM_BYTES];

	if (!test_iv())
		return 1;
	aes256Init(&aes, key);
	reference_keystream(&aes, stream);
	if (!test_ehr(stream, false) || !test_ehr(stream, true) || !test_udch(stream))
		return 1;
	puts("nxdnAesVectorTest: 8 IVs, 32 EHR slots, 9600 FACCH1 offsets, and 20 UDCH octets passed");
	return 0;
}
