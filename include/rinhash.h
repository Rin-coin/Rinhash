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
    RINHASH_OK=0, RINHASH_INVALID_ARGUMENT=1, RINHASH_CRYPTO_ERROR=2,
    RINHASH_UNSUPPORTED_BACKEND=3, RINHASH_OUT_OF_MEMORY=4, RINHASH_THREAD_ERROR=5
} rinhash_status;
/* Exactly 80 input bytes. Output unchanged on error. */
rinhash_status rinhash_compute(const uint8_t *input, size_t size, uint8_t output[32]);
/* Compare raw digest bytes, not a numeric PoW target. matched unchanged on error. */
rinhash_status rinhash_verify(const uint8_t *input, size_t size, const uint8_t expected[32], int *matched);
typedef enum {
    RINHASH_BACKEND_AUTO=0, RINHASH_BACKEND_CPU_SCALAR=1,
    RINHASH_BACKEND_CPU_SSE2=2, RINHASH_BACKEND_CPU_AVX2=3,
    RINHASH_BACKEND_CPU_AVX512=4, RINHASH_BACKEND_CPU_NEON=5,
    RINHASH_BACKEND_CUDA=6, RINHASH_BACKEND_HIP=7,
    RINHASH_BACKEND_OPENCL=8, RINHASH_BACKEND_VULKAN=9,
    RINHASH_BACKEND_METAL=10
} rinhash_backend;
/* Returns 1 only for an implemented, usable backend. AUTO selects the preferred available CPU backend. */
int rinhash_backend_available(rinhash_backend backend);
/* CPU/OS capability flags, independent of compiled backend availability. */
#define RINHASH_CPU_FEATURE_SSE2 UINT32_C(1)
#define RINHASH_CPU_FEATURE_AVX2 UINT32_C(2)
#define RINHASH_CPU_FEATURE_AVX512F UINT32_C(4)
#define RINHASH_CPU_FEATURE_NEON UINT32_C(8)
uint32_t rinhash_cpu_features(void);
/* Resolves AUTO to an available backend; with scalar fallback. */
rinhash_backend rinhash_cpu_preferred_backend(void);
/* Packed 80-byte inputs and 32-byte outputs. Buffers must not overlap.
 * Capacity arguments are bytes. Count zero accepts NULL buffers.
 * Output is unchanged on all errors, including unsupported backend. */
rinhash_status rinhash_compute_batch(rinhash_backend backend,
    const uint8_t *inputs, size_t input_bytes, size_t count,
    uint8_t *outputs, size_t output_bytes);
/* Optional OpenMP CPU parallelism. Returns 0 if not compiled in. */
int rinhash_cpu_parallel_available(void);
/* workers: 1..256; explicit >1 requires parallel support.
 * Same packed-buffer and all-or-nothing output contract as compute_batch.
 * workers is an upper bound; runtime may use fewer threads. */
rinhash_status rinhash_compute_batch_parallel(rinhash_backend backend,
    const uint8_t *inputs, size_t input_bytes, size_t count,
    uint8_t *outputs, size_t output_bytes, unsigned workers);
#ifdef __cplusplus
}
#endif
#endif
