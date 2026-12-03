#ifndef RINHASH_CUDA_STAGE_API_H
#define RINHASH_CUDA_STAGE_API_H
#include "rinhash.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Internal test entry: device 0, synchronous, bounded host batch.
 * Never registered as a full GPU provider. Output unchanged on failure. */
rinhash_status rh_cuda_blake3_test_batch(const uint8_t *input,size_t count,uint8_t *out);
/* Fixed record lengths per launch; lengths are bytes, not strides.
 * Test-only bounds: count <=4096, input length <=1024, BLAKE2b output 1..64,
 * H-prime output 1..1024. Zero-length inputs may be NULL. */
rinhash_status rh_cuda_blake2b_test_batch(const uint8_t *input,size_t count,size_t input_len,size_t output_len,int hprime,uint8_t *out);
/* Fixed 32-byte input/output, up to 4096 records; tiled scratch. */
rinhash_status rh_cuda_argon2d_test_batch(const uint8_t *input,size_t count,uint8_t *out);
/* Experimental cooperative Argon2d stage, widths 1/4/8/16/32. */
rinhash_status rh_cuda_argon2d_test_batch_width(const uint8_t *input,size_t count,uint8_t *out,unsigned width);
/* Experimental register/shuffle permutation, 16 CUDA threads per hash. */
rinhash_status rh_cuda_argon2d_test_batch_shuffle16(const uint8_t *input,size_t count,uint8_t *out);
rinhash_status rh_cuda_argon2d_test_batch_shuffle16_v2(const uint8_t *input,size_t count,uint8_t *out);
rinhash_status rh_cuda_argon2d_test_batch_swizzle16(const uint8_t *input,size_t count,uint8_t *out);
/* Direct H-prime scratch I/O, test-only variants. */
rinhash_status rh_cuda_argon2d_test_batch_direct16(const uint8_t *input,size_t count,uint8_t *out);
rinhash_status rh_cuda_argon2d_test_batch_swizzle_direct16(const uint8_t *input,size_t count,uint8_t *out);
/* Fixed 32-byte SHA3 input/output, up to 65536 records. */
rinhash_status rh_cuda_sha3_test_batch(const uint8_t *input,size_t count,uint8_t *out);
int rh_cuda_stage_test_available(void);
#ifdef __cplusplus
}
#endif
#endif
