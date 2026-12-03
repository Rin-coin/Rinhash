#include "internal.h"
#include "../gpu/backend.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

int rinhash_backend_available(rinhash_backend backend) {
    if(rh_gpu_backend_id(backend))return rh_gpu_backend_available(backend);
#ifdef RINHASH_HAVE_NEON
    if(backend==RINHASH_BACKEND_CPU_NEON)
        return (rinhash_cpu_features() & RINHASH_CPU_FEATURE_NEON)!=0;
#endif
#ifdef RINHASH_HAVE_AVX512
    if(backend==RINHASH_BACKEND_CPU_AVX512)
        return (rinhash_cpu_features() & RINHASH_CPU_FEATURE_AVX512F)!=0;
#endif
#ifdef RINHASH_HAVE_AVX2
    if(backend==RINHASH_BACKEND_CPU_AVX2)
        return (rinhash_cpu_features() & RINHASH_CPU_FEATURE_AVX2)!=0;
#endif
#ifdef RINHASH_HAVE_SSE2
    if (backend == RINHASH_BACKEND_CPU_SSE2)
        return (rinhash_cpu_features() & RINHASH_CPU_FEATURE_SSE2) != 0;
#endif
    return backend == RINHASH_BACKEND_AUTO || backend == RINHASH_BACKEND_CPU_SCALAR;
}

int rinhash_cpu_parallel_available(void) {
#ifdef RINHASH_HAVE_OPENMP
    return 1;
#else
    return 0;
#endif
}
rinhash_status rinhash_compute_batch_parallel(rinhash_backend backend,
    const uint8_t *inputs, size_t input_bytes, size_t count,
    uint8_t *outputs, size_t output_bytes, unsigned workers) {
    if (workers == 0 || workers > 256) return RINHASH_INVALID_ARGUMENT;
    if ((int)backend < 0 || backend > RINHASH_BACKEND_METAL)
        return RINHASH_INVALID_ARGUMENT;
    if(rh_gpu_backend_id(backend)) {
        if(workers!=1)return RINHASH_UNSUPPORTED_BACKEND;
        return rinhash_compute_batch_gpu(backend,0,inputs,input_bytes,count,outputs,output_bytes);
    }
    if (!rinhash_backend_available(backend)) return RINHASH_UNSUPPORTED_BACKEND;
    if (count > SIZE_MAX / RINHASH_INPUT_SIZE || count > SIZE_MAX / RINHASH_HASH_SIZE)
        return RINHASH_INVALID_ARGUMENT;
    if (workers > 1 && !rinhash_cpu_parallel_available()) return RINHASH_UNSUPPORTED_BACKEND;
    if (count == 0) return RINHASH_OK;
    size_t in_len = count * RINHASH_INPUT_SIZE;
    size_t out_len = count * RINHASH_HASH_SIZE;
    if (!inputs || !outputs || input_bytes < in_len || output_bytes < out_len)
        return RINHASH_INVALID_ARGUMENT;
    /* Compare integer addresses without adding lengths that could overflow. */
    uintptr_t a = (uintptr_t)inputs, b = (uintptr_t)outputs;
    if ((a <= b && b-a < in_len) || (b < a && a-b < out_len))
        return RINHASH_INVALID_ARGUMENT;
    if (backend == RINHASH_BACKEND_AUTO) backend = rinhash_cpu_preferred_backend();
    rinhash_status (*compute)(const uint8_t *,uint8_t *) = rh_scalar;
#ifdef RINHASH_HAVE_SSE2
    if (backend == RINHASH_BACKEND_CPU_SSE2) compute = rh_sse2;
#endif
    uint8_t *staged = malloc(out_len);
    if (!staged) return RINHASH_OUT_OF_MEMORY;
    int failure = RINHASH_OK;
    size_t width=1;
#ifdef RINHASH_HAVE_SSE2
    if(backend==RINHASH_BACKEND_CPU_SSE2) width=rh_sha3_group_width(backend);
#endif
#ifdef RINHASH_HAVE_NEON
    if(backend==RINHASH_BACKEND_CPU_NEON) width=4;
#endif
#ifdef RINHASH_HAVE_AVX512
    if(backend==RINHASH_BACKEND_CPU_AVX512) width=16;
#endif
#ifdef RINHASH_HAVE_AVX2
    if(backend==RINHASH_BACKEND_CPU_AVX2) width=8;
#endif
    size_t groups=count/width+(count%width!=0);
    if(workers>groups) workers=(unsigned)groups;
#ifdef RINHASH_HAVE_OPENMP
    #pragma omp parallel if(workers > 1) num_threads(workers) reduction(max:failure)
#endif
    {
    rh_argon_workspace workspace;
    rh_argon_workspace_begin(&workspace);
#ifdef RINHASH_HAVE_OPENMP
    #pragma omp for schedule(static)
#endif
    for(size_t g=0;g<groups;g++) {
        size_t i=g*width;
        int result;
#ifdef RINHASH_HAVE_SSE2
        if(backend==RINHASH_BACKEND_CPU_SSE2) {
            size_t n=count-i<width?count-i:width;
            result=rh_sse2_group(inputs+i*RINHASH_INPUT_SIZE,n,staged+i*RINHASH_HASH_SIZE);
        } else
#endif
#ifdef RINHASH_HAVE_NEON
        if(backend==RINHASH_BACKEND_CPU_NEON) {
            size_t n=count-i<width?count-i:width;
            result=rh_neon_group(inputs+i*RINHASH_INPUT_SIZE,n,staged+i*RINHASH_HASH_SIZE);
        } else
#endif
#ifdef RINHASH_HAVE_AVX512
        if(backend==RINHASH_BACKEND_CPU_AVX512) {
            size_t n=count-i<width?count-i:width;
            result=rh_avx512_group(inputs+i*RINHASH_INPUT_SIZE,n,staged+i*RINHASH_HASH_SIZE);
        } else
#endif
#ifdef RINHASH_HAVE_AVX2
        if(backend==RINHASH_BACKEND_CPU_AVX2) {
            size_t n=count-i<width?count-i:width;
            result=rh_avx2_group(inputs+i*RINHASH_INPUT_SIZE,n,staged+i*RINHASH_HASH_SIZE);
        } else
#endif
        result=compute(inputs+i*RINHASH_INPUT_SIZE,staged+i*RINHASH_HASH_SIZE);
        if (result > failure) failure = result;
    }
    rh_argon_workspace_end(&workspace);
    }
    rinhash_status status = (rinhash_status)failure;
    if (status == RINHASH_OK) memcpy(outputs, staged, out_len);
    free(staged);
    return status;
}

rinhash_status rinhash_compute_batch(rinhash_backend backend,
    const uint8_t *inputs, size_t input_bytes, size_t count,
    uint8_t *outputs, size_t output_bytes) {
    return rinhash_compute_batch_parallel(backend, inputs, input_bytes, count,
                                         outputs, output_bytes, 1);
}
