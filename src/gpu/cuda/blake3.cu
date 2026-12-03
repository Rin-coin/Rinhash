#include "blake3.cuh"
#include "stage_api.h"
#include <stdlib.h>
#include <string.h>
static __global__ void blake3_kernel(const uint8_t *input,size_t count,uint8_t *out){
    size_t i=(size_t)blockIdx.x*blockDim.x+threadIdx.x;
    if(i<count)rh_cuda::blake3_80(input+i*80,out+i*32);
}
extern "C" int rh_cuda_stage_test_available(void){
    int count=0;
    return cudaGetDeviceCount(&count)==cudaSuccess&&count>0;
}
static rinhash_status translate(cudaError_t e){
    if(e==cudaSuccess)return RINHASH_OK;
    if(e==cudaErrorMemoryAllocation)return RINHASH_OUT_OF_MEMORY;
    return RINHASH_DEVICE_ERROR;
}
extern "C" rinhash_status rh_cuda_blake3_test_batch(const uint8_t *input,size_t count,uint8_t *out){
    if(count>65536||(!input&&count)||(!out&&count))return RINHASH_INVALID_ARGUMENT;
    if(!rh_cuda_stage_test_available())return RINHASH_UNSUPPORTED_BACKEND;
    if(!count)return RINHASH_OK;
    int previous=0;
    cudaError_t e=cudaGetDevice(&previous);
    if(e!=cudaSuccess)return translate(e);
    e=cudaSetDevice(0);
    if(e!=cudaSuccess)return translate(e);
    uint8_t *di=NULL,*dout=NULL,*staged=(uint8_t*)malloc(count*32);
    rinhash_status status=staged?RINHASH_OK:RINHASH_OUT_OF_MEMORY;
    if(status==RINHASH_OK)status=translate(cudaMalloc((void**)&di,count*80));
    if(status==RINHASH_OK)status=translate(cudaMalloc((void**)&dout,count*32));
    if(status==RINHASH_OK)status=translate(cudaMemcpy(di,input,count*80,cudaMemcpyHostToDevice));
    if(status==RINHASH_OK){
        blake3_kernel<<<(unsigned)((count+127)/128),128>>>(di,count,dout);
        status=translate(cudaGetLastError());
        if(status==RINHASH_OK)status=translate(cudaDeviceSynchronize());
    }
    if(status==RINHASH_OK)status=translate(cudaMemcpy(staged,dout,count*32,cudaMemcpyDeviceToHost));
    if(dout){e=cudaFree(dout);if(status==RINHASH_OK)status=translate(e);}
    if(di){e=cudaFree(di);if(status==RINHASH_OK)status=translate(e);}
    e=cudaSetDevice(previous);if(status==RINHASH_OK)status=translate(e);
    if(status==RINHASH_OK)memcpy(out,staged,count*32);
    free(staged);
    return status;
}
