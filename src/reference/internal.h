#ifndef RINHASH_INTERNAL_H
#define RINHASH_INTERNAL_H
#include "rinhash.h"
void rh_blake3(const uint8_t *input, size_t len, uint8_t out[32]);
int rh_argon2d(const uint8_t input[32], uint8_t out[32]);
int rh_sha3(const uint8_t input[32], uint8_t out[32]);
rinhash_status rh_scalar(const uint8_t input[80], uint8_t out[32]);
#ifdef RINHASH_HAVE_SSE2
rinhash_status rh_sse2(const uint8_t input[80], uint8_t out[32]);
#endif
#ifdef RINHASH_HAVE_AVX2
rinhash_status rh_avx2_group(const uint8_t *input,size_t count,uint8_t *out);
#endif
#ifdef RINHASH_HAVE_AVX512
rinhash_status rh_avx512_group(const uint8_t *input,size_t count,uint8_t *out);
#endif
#ifdef RINHASH_HAVE_NEON
rinhash_status rh_neon_group(const uint8_t *input,size_t count,uint8_t *out);
#endif
#endif
