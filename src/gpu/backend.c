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

struct rinhash_gpu_session {
    void *state;
    uint8_t *staged;
    size_t max_batch;
    int poisoned;
};
rinhash_status rinhash_gpu_session_create(rinhash_backend b,uint32_t index,size_t max_batch,size_t tile_limit,rinhash_gpu_session **out){
    return rinhash_gpu_session_create_ex(b,index,max_batch,tile_limit,32,out);
}
rinhash_status rinhash_gpu_session_create_ex(rinhash_backend b,uint32_t index,size_t max_batch,size_t tile_limit,uint32_t threads_per_block,rinhash_gpu_session **out){
    return rinhash_gpu_session_create_variant(b,index,max_batch,tile_limit,threads_per_block,1,out);
}
rinhash_status rinhash_gpu_session_create_variant(rinhash_backend b,uint32_t index,size_t max_batch,size_t tile_limit,uint32_t threads_per_block,uint32_t width,rinhash_gpu_session **out){
    return rinhash_gpu_session_create_kernel(b,index,max_batch,tile_limit,threads_per_block,width,RINHASH_GPU_PERMUTATION_SHARED,out);
}
rinhash_status rinhash_gpu_session_create_kernel(rinhash_backend b,uint32_t index,size_t max_batch,size_t tile_limit,uint32_t threads_per_block,uint32_t width,rinhash_gpu_permutation permutation,rinhash_gpu_session **out){
    switch(permutation){
    case RINHASH_GPU_PERMUTATION_SHARED:break;
    case RINHASH_GPU_PERMUTATION_SHUFFLE16:
    case RINHASH_GPU_PERMUTATION_SHUFFLE16_V2:
    case RINHASH_GPU_PERMUTATION_SWIZZLE16:
    case RINHASH_GPU_PERMUTATION_DIRECT16:
    case RINHASH_GPU_PERMUTATION_SWIZZLE_DIRECT16:
        if(width!=16)return RINHASH_INVALID_ARGUMENT;
        break;
    default:return RINHASH_INVALID_ARGUMENT;
    }
    if(width!=1&&width!=4&&width!=8&&width!=16&&width!=32)return RINHASH_INVALID_ARGUMENT;
    if(!threads_per_block)threads_per_block=32;
    if(threads_per_block!=32&&threads_per_block!=64&&threads_per_block!=128&&threads_per_block!=256)return RINHASH_INVALID_ARGUMENT;
    if(!out||!rh_gpu_backend_id(b)||!max_batch||max_batch>SIZE_MAX/80||tile_limit>65536)
        return RINHASH_INVALID_ARGUMENT;
    if(b!=RINHASH_BACKEND_CUDA)return RINHASH_UNSUPPORTED_BACKEND;
#ifndef RINHASH_HAVE_CUDA
    (void)index;return RINHASH_UNSUPPORTED_BACKEND;
#else
    uint32_t n=0;
    rinhash_status s=rinhash_gpu_device_count(b,&n);
    if(s!=RINHASH_OK)return s;
    if(!n)return RINHASH_UNSUPPORTED_BACKEND;
    if(index>=n)return RINHASH_INVALID_ARGUMENT;
    rinhash_gpu_session *p=calloc(1,sizeof *p);
    if(!p)return RINHASH_OUT_OF_MEMORY;
    p->max_batch=max_batch;
    p->staged=malloc(max_batch*32);
    if(!p->staged){free(p);return RINHASH_OUT_OF_MEMORY;}
    s=rh_cuda_session_create(index,max_batch,tile_limit,threads_per_block,width,permutation,&p->state);
    if(s!=RINHASH_OK){free(p->staged);free(p);return s;}
    *out=p;return RINHASH_OK;
#endif
}
rinhash_status rinhash_gpu_session_compute(rinhash_gpu_session *p,const uint8_t *inputs,size_t input_bytes,size_t count,uint8_t *outputs,size_t output_bytes){
    if(!p||count>p->max_batch)return RINHASH_INVALID_ARGUMENT;
    if(p->poisoned)return RINHASH_DEVICE_ERROR;
    if(!count)return RINHASH_OK;
    size_t in_len=count*80,out_len=count*32;
    if(!inputs||!outputs||input_bytes<in_len||output_bytes<out_len)return RINHASH_INVALID_ARGUMENT;
    uintptr_t a=(uintptr_t)inputs,b=(uintptr_t)outputs;
    if((a<=b&&b-a<in_len)||(b<a&&a-b<out_len))return RINHASH_INVALID_ARGUMENT;
#ifdef RINHASH_HAVE_CUDA
    rinhash_status s=rh_cuda_session_compute(p->state,inputs,count,p->staged);
    if(s!=RINHASH_OK){p->poisoned=1;return s;}
    memcpy(outputs,p->staged,out_len);return RINHASH_OK;
#else
    return RINHASH_UNSUPPORTED_BACKEND;
#endif
}
rinhash_status rinhash_gpu_session_destroy(rinhash_gpu_session *p){
    if(!p)return RINHASH_OK;
    rinhash_status s=RINHASH_UNSUPPORTED_BACKEND;
#ifdef RINHASH_HAVE_CUDA
    s=rh_cuda_session_destroy(p->state);
#endif
    free(p->staged);free(p);return s;
}

static int overlaps(const void *a,size_t alen,const void *b,size_t blen){
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    return alen&&blen&&((x<=y&&y-x<alen)||(y<x&&x-y<blen));
}
rinhash_status rinhash_gpu_session_get_info(rinhash_gpu_session *p,rinhash_gpu_session_info *out){
    if(!p||!out)return RINHASH_INVALID_ARGUMENT;
    if(p->poisoned)return RINHASH_DEVICE_ERROR;
#ifdef RINHASH_HAVE_CUDA
    rinhash_gpu_session_info tmp={0};
    rinhash_status s=rh_cuda_session_get_info(p->state,&tmp);
    if(s==RINHASH_OK)*out=tmp;
    return s;
#else
    return RINHASH_UNSUPPORTED_BACKEND;
#endif
}
rinhash_status rinhash_gpu_session_compute_profiled(rinhash_gpu_session *p,const uint8_t *inputs,size_t input_bytes,size_t count,uint8_t *outputs,size_t output_bytes,rinhash_gpu_profile *profile){
    if(!p||!profile||count>p->max_batch)return RINHASH_INVALID_ARGUMENT;
    if(p->poisoned)return RINHASH_DEVICE_ERROR;
    rinhash_gpu_profile tmp={0};
    if(!count){*profile=tmp;return RINHASH_OK;}
    size_t in_len=count*80,out_len=count*32;
    if(!inputs||!outputs||input_bytes<in_len||output_bytes<out_len||
       overlaps(inputs,in_len,outputs,out_len)||overlaps(profile,sizeof *profile,inputs,in_len)||
       overlaps(profile,sizeof *profile,outputs,out_len))return RINHASH_INVALID_ARGUMENT;
#ifdef RINHASH_HAVE_CUDA
    rinhash_status s=rh_cuda_session_compute_profiled(p->state,inputs,count,p->staged,&tmp);
    if(s!=RINHASH_OK){p->poisoned=1;return s;}
    memcpy(outputs,p->staged,out_len);*profile=tmp;return RINHASH_OK;
#else
    return RINHASH_UNSUPPORTED_BACKEND;
#endif
}
