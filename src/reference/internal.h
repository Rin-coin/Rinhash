#ifndef RINHASH_INTERNAL_H
#define RINHASH_INTERNAL_H
#include "rinhash.h"
void rh_secure_zero(void *memory,size_t size);
int rh_digest_equal32(const uint8_t a[32],const uint8_t b[32]);
int rh_blake2b(const uint8_t *input,size_t len,uint8_t *out,size_t n);
int rh_argon_hprime(const uint8_t *input,size_t len,uint8_t *out,size_t n);
int rh_blake3_native80(const uint8_t input[80],uint8_t out[32]);
int rh_blake3_oracle_available(void);
int rh_blake3_oracle(const uint8_t *input,size_t len,uint8_t out[32]);
int rh_blake3(const uint8_t *input, size_t len, uint8_t out[32]);
typedef struct rh_argon_workspace {
    uint8_t *memory;
    size_t capacity;
    int leased;
    struct rh_argon_workspace *previous;
} rh_argon_workspace;
void rh_argon_workspace_begin(rh_argon_workspace *ws);
void rh_argon_workspace_end(rh_argon_workspace *ws);
uint8_t *rh_argon_scratch_acquire(size_t bytes);
void rh_argon_scratch_release(uint8_t *p,size_t bytes);
int rh_argon2d_oracle_available(void);
int rh_argon2d_oracle(const uint8_t input[32],uint8_t out[32]);
typedef void (*rh_argon_permute_fn)(uint64_t v[16]);
typedef void (*rh_argon_permute2_fn)(uint64_t a[16],uint64_t b[16]);
#ifdef RINHASH_HAVE_AVX512
void rh_argon_permute2_avx512(uint64_t a[16],uint64_t b[16]);
#endif
int rh_argon2d_native_with_permute2(const uint8_t input[32],uint8_t out[32],rh_argon_permute2_fn pair);
void rh_argon_permute_scalar(uint64_t v[16]);
#ifdef RINHASH_HAVE_NEON
void rh_argon_permute_neon(uint64_t v[16]);
#endif
#ifdef RINHASH_HAVE_SSE2
void rh_argon_permute_sse2(uint64_t v[16]);
#endif
#ifdef RINHASH_HAVE_AVX2
void rh_argon_permute_avx2(uint64_t v[16]);
#endif
int rh_argon2d_native_with_permute(const uint8_t input[32],uint8_t out[32],rh_argon_permute_fn permute);
int rh_argon2d_native(const uint8_t input[32],uint8_t out[32]);
/* Explicit CPU stage selection; scalar when the matching opt-in is absent. */
rinhash_backend rh_argon2d_native_backend(rinhash_backend requested);
int rh_argon2d_for_backend(rinhash_backend backend,const uint8_t input[32],uint8_t out[32]);
int rh_argon2d_native_for_backend(rinhash_backend backend,const uint8_t input[32],uint8_t out[32]);
int rh_argon2d(const uint8_t input[32], uint8_t out[32]);
void rh_keccak_f1600(uint64_t a[25]);
#ifdef RINHASH_HAVE_SSE2
int rh_sha3_sse2_group(const uint8_t *input,size_t count,uint8_t *out);
rinhash_status rh_sse2_group(const uint8_t *input,size_t count,uint8_t *out);
#endif
#ifdef RINHASH_HAVE_AVX2
int rh_sha3_avx2_group(const uint8_t *input,size_t count,uint8_t *out);
#endif
#ifdef RINHASH_HAVE_AVX512
int rh_sha3_avx512_group(const uint8_t *input,size_t count,uint8_t *out);
#endif
#ifdef RINHASH_HAVE_NEON
int rh_sha3_neon_group(const uint8_t *input,size_t count,uint8_t *out);
#endif
int rh_sha3_native(const uint8_t input[32],uint8_t out[32]);
int rh_sha3_oracle_available(void);
int rh_sha3_oracle(const uint8_t input[32],uint8_t out[32]);
size_t rh_sha3_group_width(rinhash_backend backend);
int rh_sha3_group_for_backend(rinhash_backend backend,const uint8_t *input,size_t count,uint8_t *out);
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
