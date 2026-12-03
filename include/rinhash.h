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
    RINHASH_UNSUPPORTED_BACKEND=3, RINHASH_OUT_OF_MEMORY=4, RINHASH_THREAD_ERROR=5,
    RINHASH_DEVICE_ERROR=6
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
/* GPU devices are indexed per backend; indices are runtime-local, not persistent IDs.
 * On success count may be zero. Outputs are unchanged on error. */
rinhash_status rinhash_gpu_device_count(rinhash_backend backend,uint32_t *count);
#define RINHASH_GPU_DEVICE_NAME_SIZE 128u
typedef struct {
    uint32_t index;
    uint32_t reserved;
    uint64_t total_memory_bytes; /* zero when unknown */
    char name[RINHASH_GPU_DEVICE_NAME_SIZE]; /* NUL-terminated UTF-8 */
} rinhash_gpu_device_info;
rinhash_status rinhash_gpu_get_device_info(rinhash_backend backend,uint32_t index,
    rinhash_gpu_device_info *info);
/* Explicit device; synchronous packed batch, no CPU fallback.
 * Same capacity, non-overlap, and atomic output contract as compute_batch. */
rinhash_status rinhash_compute_batch_gpu(rinhash_backend backend,uint32_t device_index,
    const uint8_t *inputs,size_t input_bytes,size_t count,
    uint8_t *outputs,size_t output_bytes);
/* Explicit reusable GPU session. Calls on one session must be serialized by
 * the caller, including destroy; different sessions are independent.
 * max_batch bounds host staging, tile_limit bounds device allocation (0=4096).
 * Create leaves *out unchanged on failure. Destroy consumes the handle even
 * when cleanup reports an error. NULL destroy is a no-op.
 * A runtime compute failure poisons the session; destroy and recreate it.
 * Scratch is cleared after each nonempty request (best effort on errors).
 * No fallback, no changes to the existing one-shot API. */
typedef struct rinhash_gpu_session rinhash_gpu_session;
rinhash_status rinhash_gpu_session_create(rinhash_backend backend,uint32_t device_index,
    size_t max_batch,size_t tile_limit,rinhash_gpu_session **out);
/* Explicit launch geometry for experimental CUDA sessions.
 * threads_per_block: 32, 64, 128 or 256; zero selects the legacy 32.
 * Unsupported geometry is rejected before allocation. */
rinhash_status rinhash_gpu_session_create_ex(rinhash_backend backend,uint32_t device_index,
    size_t max_batch,size_t tile_limit,uint32_t threads_per_block,rinhash_gpu_session **out);
/* Explicit experimental execution width: 1, 4, 8, 16, 32.
 * Width is CUDA threads per independent hash, not Argon2 logical lanes.
 * Legacy constructors retain width 1. */
rinhash_status rinhash_gpu_session_create_variant(rinhash_backend backend,uint32_t device_index,
    size_t max_batch,size_t tile_limit,uint32_t threads_per_block,uint32_t width,rinhash_gpu_session **out);
/* Explicit permutation implementation; legacy constructors use SHARED.
 * Non-SHARED variants require width 16. Both shuffle variants use no
 * dynamic permutation shared memory; other variants use the SHARED size.
 * DIRECT variants additionally select direct H-prime scratch I/O. */
typedef enum {
    RINHASH_GPU_PERMUTATION_SHARED=0,
    RINHASH_GPU_PERMUTATION_SHUFFLE16=1,
    RINHASH_GPU_PERMUTATION_SHUFFLE16_V2=2,
    RINHASH_GPU_PERMUTATION_SWIZZLE16=3,
    RINHASH_GPU_PERMUTATION_DIRECT16=4,
    RINHASH_GPU_PERMUTATION_SWIZZLE_DIRECT16=5
} rinhash_gpu_permutation;
rinhash_status rinhash_gpu_session_create_kernel(rinhash_backend backend,uint32_t device_index,
    size_t max_batch,size_t tile_limit,uint32_t threads_per_block,uint32_t width,
    rinhash_gpu_permutation permutation,rinhash_gpu_session **out);
rinhash_status rinhash_gpu_session_compute(rinhash_gpu_session *session,
    const uint8_t *inputs,size_t input_bytes,size_t count,uint8_t *outputs,size_t output_bytes);
rinhash_status rinhash_gpu_session_destroy(rinhash_gpu_session *session);
/* Session resource snapshot (not a measurement of peak VRAM). */
typedef struct {
    uint64_t tile_capacity, device_buffer_bytes;
    uint64_t local_bytes_per_thread, static_shared_bytes_per_block;
    uint32_t threads_per_block, registers_per_thread, multiprocessors;
    uint32_t active_blocks_per_sm, max_threads_per_sm;
    uint32_t reserved;
} rinhash_gpu_session_info;
typedef struct {
    uint64_t hashes, tiles;
    double h2d_ms, kernel_ms, d2h_ms, clear_ms;
} rinhash_gpu_profile;
/* Opt-in profiling only. A successful profiled request reports sums of
 * CUDA stream event intervals, not host wall time or kernel occupancy.
 * Profile and output remain unchanged on failure. Profile must not overlap
 * input/output buffers. Zero-count request returns a zero profile. */
rinhash_status rinhash_gpu_session_get_info(rinhash_gpu_session *session,rinhash_gpu_session_info *out);
rinhash_status rinhash_gpu_session_compute_profiled(rinhash_gpu_session *session,
    const uint8_t *inputs,size_t input_bytes,size_t count,uint8_t *outputs,size_t output_bytes,
    rinhash_gpu_profile *profile);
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
