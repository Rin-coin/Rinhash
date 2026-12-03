#include "blake2b.cuh"
#include "stage_api.h"
#include <stdlib.h>
#include <string.h>
static __global__ void b2_kernel(const uint8_t *input,size_t count,size_t in_len,size_t out_len,int hp,uint8_t *out){
    size_t i=(size_t)blockIdx.x*blockDim.x+threadIdx.x;
    if(i>=count)return;
    const uint8_t *p=in_len?input+i*in_len:nullptr;
    if(hp)rh_cuda::b2::hprime(p,in_len,out+i*out_len,out_len);
    else rh_cuda::b2::hash(p,in_len,out+i*out_len,out_len);
}
static rinhash_status translate(cudaError_t e){
    if(e==cudaSuccess)return RINHASH_OK;
    if(e==cudaErrorMemoryAllocation)return RINHASH_OUT_OF_MEMORY;
    return RINHASH_DEVICE_ERROR;
}
extern "C" rinhash_status rh_cuda_blake2b_test_batch(const uint8_t *input,size_t count,size_t in_len,size_t out_len,int hp,uint8_t *out){
    if(count>4096||in_len>1024||(hp!=0&&hp!=1)||!out_len||out_len>(hp?1024u:64u)||(!input&&count&&in_len)||(!out&&count))return RINHASH_INVALID_ARGUMENT;
    if(!rh_cuda_stage_test_available())return RINHASH_UNSUPPORTED_BACKEND;
    if(!count)return RINHASH_OK;
    const size_t in_bytes=count*in_len,out_bytes=count*out_len;
    int previous=0;
    cudaError_t e=cudaGetDevice(&previous);
    if(e!=cudaSuccess)return translate(e);
    e=cudaSetDevice(0);
    if(e!=cudaSuccess)return translate(e);
    uint8_t *di=nullptr,*dout=nullptr,*staged=(uint8_t*)malloc(out_bytes);
    rinhash_status status=staged?RINHASH_OK:RINHASH_OUT_OF_MEMORY;
    if(status==RINHASH_OK&&in_bytes)status=translate(cudaMalloc((void**)&di,in_bytes));
    if(status==RINHASH_OK)status=translate(cudaMalloc((void**)&dout,out_bytes));
    if(status==RINHASH_OK&&in_bytes)status=translate(cudaMemcpy(di,input,in_bytes,cudaMemcpyHostToDevice));
    if(status==RINHASH_OK){
        b2_kernel<<<(unsigned)((count+63)/64),64>>>(di,count,in_len,out_len,hp,dout);
        status=translate(cudaGetLastError());
        if(status==RINHASH_OK)status=translate(cudaDeviceSynchronize());
    }
    if(status==RINHASH_OK)status=translate(cudaMemcpy(staged,dout,out_bytes,cudaMemcpyDeviceToHost));
    if(dout){e=cudaFree(dout);if(status==RINHASH_OK)status=translate(e);}
    if(di){e=cudaFree(di);if(status==RINHASH_OK)status=translate(e);}
    e=cudaSetDevice(previous);if(status==RINHASH_OK)status=translate(e);
    if(status==RINHASH_OK)memcpy(out,staged,out_bytes);
    free(staged);
    return status;
}
