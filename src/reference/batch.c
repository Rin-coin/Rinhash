#include "rinhash.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

int rinhash_backend_available(rinhash_backend backend) {
    return backend == RINHASH_BACKEND_AUTO || backend == RINHASH_BACKEND_CPU_SCALAR;
}

rinhash_status rinhash_compute_batch(rinhash_backend backend,
    const uint8_t *inputs, size_t input_bytes, size_t count,
    uint8_t *outputs, size_t output_bytes) {
    if ((int)backend < 0 || backend > RINHASH_BACKEND_METAL)
        return RINHASH_INVALID_ARGUMENT;
    if (!rinhash_backend_available(backend)) return RINHASH_UNSUPPORTED_BACKEND;
    if (count > SIZE_MAX / RINHASH_INPUT_SIZE || count > SIZE_MAX / RINHASH_HASH_SIZE)
        return RINHASH_INVALID_ARGUMENT;
    if (count == 0) return RINHASH_OK;
    size_t in_len = count * RINHASH_INPUT_SIZE;
    size_t out_len = count * RINHASH_HASH_SIZE;
    if (!inputs || !outputs || input_bytes < in_len || output_bytes < out_len)
        return RINHASH_INVALID_ARGUMENT;
    /* Compare integer addresses without adding lengths that could overflow. */
    uintptr_t a = (uintptr_t)inputs, b = (uintptr_t)outputs;
    if ((a <= b && b-a < in_len) || (b < a && a-b < out_len))
        return RINHASH_INVALID_ARGUMENT;
    uint8_t *staged = malloc(out_len);
    if (!staged) return RINHASH_OUT_OF_MEMORY;
    rinhash_status status = RINHASH_OK;
    for (size_t i=0; i<count; ++i) {
        status = rinhash_compute(inputs+i*RINHASH_INPUT_SIZE, RINHASH_INPUT_SIZE,
                                 staged+i*RINHASH_HASH_SIZE);
        if (status != RINHASH_OK) break;
    }
    if (status == RINHASH_OK) memcpy(outputs, staged, out_len);
    free(staged);
    return status;
}
