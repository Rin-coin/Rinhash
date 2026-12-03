#ifndef RINHASH_GPU_BACKEND_H
#define RINHASH_GPU_BACKEND_H
#include "rinhash.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Internal synchronous provider contract. No provider may write caller-owned
 * output directly; the common layer supplies a temporary staging buffer.
 * Providers own all runtime resources and release them before return.
 * Count/info calls must not change the caller's current device permanently. */
typedef struct {
    rinhash_status (*count)(uint32_t *count);
    rinhash_status (*info)(uint32_t index,rinhash_gpu_device_info *info);
    rinhash_status (*compute)(uint32_t index,const uint8_t *input,size_t count,uint8_t *staged);
} rh_gpu_provider;
const rh_gpu_provider *rh_gpu_provider_for_backend(rinhash_backend backend);
int rh_gpu_backend_id(rinhash_backend backend);
int rh_gpu_backend_available(rinhash_backend backend);
/* Private injection seam for deterministic tests; no mutable global registry. */
rinhash_status rh_gpu_execute(const rh_gpu_provider *provider,uint32_t index,
    const uint8_t *inputs,size_t input_bytes,size_t count,uint8_t *outputs,size_t output_bytes);
#ifdef RINHASH_HAVE_CUDA
extern const rh_gpu_provider rh_cuda_provider;
#endif
#ifdef RINHASH_HAVE_HIP
extern const rh_gpu_provider rh_hip_provider;
#endif
#ifdef RINHASH_HAVE_OPENCL
extern const rh_gpu_provider rh_opencl_provider;
#endif
#ifdef RINHASH_HAVE_VULKAN
extern const rh_gpu_provider rh_vulkan_provider;
#endif
#ifdef RINHASH_HAVE_METAL
extern const rh_gpu_provider rh_metal_provider;
#endif
#ifdef __cplusplus
}
#endif
#endif
