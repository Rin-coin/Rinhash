#include "internal.h"
#include <string.h>
rinhash_status rinhash_compute(const uint8_t *input, size_t size, uint8_t output[32]) {
    uint8_t digest[32];
    if (!input || !output || size != RINHASH_INPUT_SIZE) return RINHASH_INVALID_ARGUMENT;
    rinhash_status status = rh_scalar(input, digest);
    if (status == RINHASH_OK) memcpy(output, digest, sizeof digest);
    rh_secure_zero(digest,sizeof digest);
    return status;
}
rinhash_status rinhash_verify(const uint8_t *input, size_t size, const uint8_t expected[32], int *matched) {
    uint8_t digest[32];
    if (!expected || !matched) return RINHASH_INVALID_ARGUMENT;
    rinhash_status status = rinhash_compute(input, size, digest);
    if (status == RINHASH_OK) *matched = rh_digest_equal32(digest, expected);
    rh_secure_zero(digest,sizeof digest);
    return status;
}
