#include "../backend.h"
#include "blake3.cuh"
#include "argon2d.cuh"
#include "sha3.cuh"
#include <string.h>
namespace {
constexpr size_t scratch_per_record=64*sizeof(rh_cuda::a2::block);
constexpr size_t bytes_per_record=scratch_per_record+80+32;
constexpr size_t max_tile=4096;
constexpr unsigned threads=32;
static rinhash_status translate(cudaError_t e){
    if(e==cudaSuccess)return RINHASH_OK;
    if(e==cudaErrorMemoryAllocation)return RINHASH_OUT_OF_MEMORY;
    return RINHASH_DEVICE_ERROR;
}
static rinhash_status count(uint32_t *out){
    int n=0;cudaError_t e=cudaGetDeviceCount(&n);
    if(e==cudaErrorNoDevice){*out=0;return RINHASH_OK;}
    if(e!=cudaSuccess)return translate(e);
    *out=(uint32_t)n;return RINHASH_OK;
}
static rinhash_status info(uint32_t index,rinhash_gpu_device_info *out){
    cudaDeviceProp p;
    cudaError_t e=cudaGetDeviceProperties(&p,(int)index);
    if(e!=cudaSuccess)return translate(e);
    out->total_memory_bytes=(uint64_t)p.totalGlobalMem;
    size_t n=0;
    while(n+1<sizeof out->name&&n<sizeof p.name&&p.name[n]){out->name[n]=p.name[n];n++;}
    out->name[n]=0;
    return RINHASH_OK;
}
static __global__ void pipeline(const uint8_t *input,size_t n,uint8_t *out,rh_cuda::a2::block *scratch){
    size_t i=(size_t)blockIdx.x*blockDim.x+threadIdx.x;
    if(i>=n)return;
    uint8_t first[32],second[32];
    rh_cuda::blake3_80(input+i*80,first);
    rh_cuda::a2::hash32(first,second,scratch+i*64);
    rh_cuda::s3::hash32(second,out+i*32);
}
static void record(cudaError_t e,rinhash_status &status){
    if(status==RINHASH_OK&&e!=cudaSuccess)status=translate(e);
}
static rinhash_status compute(uint32_t index,const uint8_t *input,size_t count,uint8_t *staged){
    int previous=0;
    cudaError_t e=cudaGetDevice(&previous);
    if(e!=cudaSuccess)return translate(e);
    e=cudaSetDevice((int)index);
    if(e!=cudaSuccess)return translate(e);
    rinhash_status status=RINHASH_OK;
    cudaStream_t stream=nullptr;
    uint8_t *di=nullptr,*dout=nullptr;
    rh_cuda::a2::block *scratch=nullptr;
    size_t free_bytes=0,total_bytes=0,tile=0;
    record(cudaMemGetInfo(&free_bytes,&total_bytes),status);
    if(status==RINHASH_OK){
        /* Use at most half the reported free memory and a hard tile cap.
         * This is a conservative bound, not a reservation or occupancy tuner. */
        tile=(free_bytes/2)/bytes_per_record;
        if(tile>max_tile)tile=max_tile;
        if(tile>count)tile=count;
        if(!tile)status=RINHASH_OUT_OF_MEMORY;
    }
    if(status==RINHASH_OK)record(cudaStreamCreateWithFlags(&stream,cudaStreamNonBlocking),status);
    if(status==RINHASH_OK)record(cudaMalloc((void**)&di,tile*80),status);
    if(status==RINHASH_OK)record(cudaMalloc((void**)&dout,tile*32),status);
    if(status==RINHASH_OK)record(cudaMalloc((void**)&scratch,tile*scratch_per_record),status);
    for(size_t offset=0;offset<count&&status==RINHASH_OK;){
        size_t n=count-offset<tile?count-offset:tile;
        record(cudaMemcpyAsync(di,input+offset*80,n*80,cudaMemcpyHostToDevice,stream),status);
        if(status==RINHASH_OK){
            pipeline<<<(unsigned)((n+threads-1)/threads),threads,0,stream>>>(di,n,dout,scratch);
            record(cudaGetLastError(),status);
        }
        if(status==RINHASH_OK)record(cudaMemcpyAsync(staged+offset*32,dout,n*32,cudaMemcpyDeviceToHost,stream),status);
        if(status==RINHASH_OK)record(cudaStreamSynchronize(stream),status);
        offset+=n;
    }
    /* Always attempt synchronization and cleanup, even after an error. */
    if(stream){
        if(scratch)record(cudaMemsetAsync(scratch,0,tile*scratch_per_record,stream),status);
        record(cudaStreamSynchronize(stream),status);
    }
    if(scratch)record(cudaFree(scratch),status);
    if(dout)record(cudaFree(dout),status);
    if(di)record(cudaFree(di),status);
    if(stream)record(cudaStreamDestroy(stream),status);
    record(cudaSetDevice(previous),status);
    return status;
}
}
extern "C" const rh_gpu_provider rh_cuda_provider={count,info,compute};
