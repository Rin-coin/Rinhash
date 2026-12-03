#include "backend.h"
#include <stdlib.h>
#include <string.h>
int rh_gpu_backend_id(rinhash_backend b){
    return b>=RINHASH_BACKEND_CUDA&&b<=RINHASH_BACKEND_METAL;
}
const rh_gpu_provider *rh_gpu_provider_for_backend(rinhash_backend b){
    switch(b){
#ifdef RINHASH_HAVE_CUDA
    case RINHASH_BACKEND_CUDA:return &rh_cuda_provider;
#endif
#ifdef RINHASH_HAVE_HIP
    case RINHASH_BACKEND_HIP:return &rh_hip_provider;
#endif
#ifdef RINHASH_HAVE_OPENCL
    case RINHASH_BACKEND_OPENCL:return &rh_opencl_provider;
#endif
#ifdef RINHASH_HAVE_VULKAN
    case RINHASH_BACKEND_VULKAN:return &rh_vulkan_provider;
#endif
#ifdef RINHASH_HAVE_METAL
    case RINHASH_BACKEND_METAL:return &rh_metal_provider;
#endif
    default:return NULL;
    }
}
static rinhash_status provider_count(const rh_gpu_provider *p,uint32_t *count){
    if(!p||!p->count||!p->info||!p->compute)return RINHASH_UNSUPPORTED_BACKEND;
    return p->count(count);
}
rinhash_status rinhash_gpu_device_count(rinhash_backend b,uint32_t *count){
    if(!count||!rh_gpu_backend_id(b))return RINHASH_INVALID_ARGUMENT;
    uint32_t n=0;
    rinhash_status s=provider_count(rh_gpu_provider_for_backend(b),&n);
    if(s==RINHASH_OK)*count=n;
    return s;
}
int rh_gpu_backend_available(rinhash_backend b){
    uint32_t n=0;
    return rinhash_gpu_device_count(b,&n)==RINHASH_OK&&n>0;
}
rinhash_status rinhash_gpu_get_device_info(rinhash_backend b,uint32_t index,rinhash_gpu_device_info *info){
    if(!info||!rh_gpu_backend_id(b))return RINHASH_INVALID_ARGUMENT;
    const rh_gpu_provider *p=rh_gpu_provider_for_backend(b);
    uint32_t n=0;rinhash_status s=provider_count(p,&n);
    if(s!=RINHASH_OK)return s;
    if(!n)return RINHASH_UNSUPPORTED_BACKEND;
    if(index>=n)return RINHASH_INVALID_ARGUMENT;
    rinhash_gpu_device_info tmp={0};
    s=p->info(index,&tmp);
    if(s==RINHASH_OK){
        tmp.index=index;tmp.reserved=0;tmp.name[sizeof tmp.name-1]=0;
        *info=tmp;
    }
    return s;
}
rinhash_status rh_gpu_execute(const rh_gpu_provider *p,uint32_t index,
    const uint8_t *inputs,size_t input_bytes,size_t count,uint8_t *outputs,size_t output_bytes){
    if(count>SIZE_MAX/RINHASH_INPUT_SIZE||count>SIZE_MAX/RINHASH_HASH_SIZE)return RINHASH_INVALID_ARGUMENT;
    uint32_t n=0;rinhash_status s=provider_count(p,&n);
    if(s!=RINHASH_OK)return s;
    if(!n)return RINHASH_UNSUPPORTED_BACKEND;
    if(index>=n)return RINHASH_INVALID_ARGUMENT;
    if(!count)return RINHASH_OK;
    size_t in_len=count*RINHASH_INPUT_SIZE,out_len=count*RINHASH_HASH_SIZE;
    if(!inputs||!outputs||input_bytes<in_len||output_bytes<out_len)return RINHASH_INVALID_ARGUMENT;
    uintptr_t a=(uintptr_t)inputs,b=(uintptr_t)outputs;
    if((a<=b&&b-a<in_len)||(b<a&&a-b<out_len))return RINHASH_INVALID_ARGUMENT;
    uint8_t *staged=malloc(out_len);
    if(!staged)return RINHASH_OUT_OF_MEMORY;
    s=p->compute(index,inputs,count,staged);
    if(s==RINHASH_OK)memcpy(outputs,staged,out_len);
    free(staged);
    return s;
}
rinhash_status rinhash_compute_batch_gpu(rinhash_backend b,uint32_t index,
    const uint8_t *inputs,size_t input_bytes,size_t count,uint8_t *outputs,size_t output_bytes){
    if(!rh_gpu_backend_id(b))return RINHASH_INVALID_ARGUMENT;
    return rh_gpu_execute(rh_gpu_provider_for_backend(b),index,inputs,input_bytes,count,outputs,output_bytes);
}
