#include "internal.h"
rinhash_status rh_scalar(const uint8_t input[80], uint8_t out[32]) {
    uint8_t first[32], second[32];
    if(!rh_blake3(input,80,first))return RINHASH_CRYPTO_ERROR;
    if (!rh_argon2d_for_backend(RINHASH_BACKEND_CPU_SCALAR,first, second) || !rh_sha3(second, out)) return RINHASH_CRYPTO_ERROR;
    return RINHASH_OK;
}
