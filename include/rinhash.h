#ifndef RINHASH_H
#define RINHASH_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define RINHASH_INPUT_SIZE 80u
#define RINHASH_HASH_SIZE 32u
#define RINHASH_ALGORITHM_VERSION 1u
typedef enum {
    RINHASH_OK=0, RINHASH_INVALID_ARGUMENT=1, RINHASH_CRYPTO_ERROR=2
} rinhash_status;
/* Exactly 80 input bytes. Output unchanged on error. */
rinhash_status rinhash_compute(const uint8_t *input, size_t size, uint8_t output[32]);
/* Compare raw digest bytes, not a numeric PoW target. matched unchanged on error. */
rinhash_status rinhash_verify(const uint8_t *input, size_t size, const uint8_t expected[32], int *matched);
#ifdef __cplusplus
}
#endif
#endif
