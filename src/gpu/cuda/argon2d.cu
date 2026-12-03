#include "argon2d.cuh"
#include "argon2d_cooperative.cuh"
#include "argon2d_shuffle.cuh"
#include "stage_api.h"
#include <stdlib.h>
#include <string.h>
static __global__ void argon_kernel(const uint8_t *in,size_t count,uint8_t *out,rh_cuda::a2::block *scratch){
    size_t i=(size_t)blockIdx.x*blockDim.x+threadIdx.x;
    if(i<count)rh_cuda::a2::hash32(in+i*32,out+i*32,scratch+i*64);
}
template<unsigned W,bool Swizzle=false,bool Direct=false> static __global__ void argon_coop_kernel(const uint8_t *in,size_t count,uint8_t *out,rh_cuda::a2::block *scratch){
    __shared__ rh_cuda::a2::block z[32/W];
    size_t i=((size_t)blockIdx.x*blockDim.x+threadIdx.x)/W;
    if(i>=count)return;
    rh_cuda::a2::coop_hash32<W,Swizzle,Direct>(in+i*32,out+i*32,scratch+i*64,z+threadIdx.x/W);
}
template<bool V2=false> static __global__ void argon_shuffle_kernel(const uint8_t *in,size_t count,uint8_t *out,rh_cuda::a2::block *scratch){
    size_t i=((size_t)blockIdx.x*blockDim.x+threadIdx.x)/16;
    if(i<count)rh_cuda::a2::shuffle_hash32_16<V2>(in+i*32,out+i*32,scratch+i*64);
}
static rinhash_status translate(cudaError_t e){
    return e==cudaSuccess?RINHASH_OK:e==cudaErrorMemoryAllocation?RINHASH_OUT_OF_MEMORY:RINHASH_DEVICE_ERROR;
}
static rinhash_status argon_test_batch(const uint8_t *input,size_t count,uint8_t *out,unsigned width,unsigned variant){
    if(variant>5||(variant&&width!=16))return RINHASH_INVALID_ARGUMENT;
    if(width!=1&&width!=4&&width!=8&&width!=16&&width!=32)return RINHASH_INVALID_ARGUMENT;
    if(count>4096||(!input&&count)||(!out&&count))return RINHASH_INVALID_ARGUMENT;
    if(!rh_cuda_stage_test_available())return RINHASH_UNSUPPORTED_BACKEND;
    if(!count)return RINHASH_OK;
    int previous=0;
    cudaError_t e=cudaGetDevice(&previous);
    if(e!=cudaSuccess)return translate(e);
    e=cudaSetDevice(0);
    if(e!=cudaSuccess)return translate(e);
    const size_t tile=count<256?count:256;
    const size_t scratch_bytes=tile*64*sizeof(rh_cuda::a2::block);
    uint8_t *di=nullptr,*dout=nullptr,*staged=(uint8_t*)malloc(count*32);
    rh_cuda::a2::block *scratch=nullptr;
    rinhash_status status=staged?RINHASH_OK:RINHASH_OUT_OF_MEMORY;
    if(status==RINHASH_OK)status=translate(cudaMalloc((void**)&di,tile*32));
    if(status==RINHASH_OK)status=translate(cudaMalloc((void**)&dout,tile*32));
    if(status==RINHASH_OK)status=translate(cudaMalloc((void**)&scratch,scratch_bytes));
    for(size_t offset=0;offset<count&&status==RINHASH_OK;){
        size_t n=count-offset<tile?count-offset:tile;
        status=translate(cudaMemcpy(di,input+offset*32,n*32,cudaMemcpyHostToDevice));
        if(status==RINHASH_OK){
            unsigned grid=(unsigned)((n*width+31)/32);
            if(variant==1)argon_shuffle_kernel<false><<<grid,32>>>(di,n,dout,scratch);
            else if(variant==2)argon_shuffle_kernel<true><<<grid,32>>>(di,n,dout,scratch);
            else if(variant==3)argon_coop_kernel<16,true><<<grid,32>>>(di,n,dout,scratch);
            else if(variant==4)argon_coop_kernel<16,false,true><<<grid,32>>>(di,n,dout,scratch);
            else if(variant==5)argon_coop_kernel<16,true,true><<<grid,32>>>(di,n,dout,scratch);
            else switch(width){
            case 1:argon_kernel<<<grid,32>>>(di,n,dout,scratch);break;
            case 4:argon_coop_kernel<4><<<grid,32>>>(di,n,dout,scratch);break;
            case 8:argon_coop_kernel<8><<<grid,32>>>(di,n,dout,scratch);break;
            case 16:argon_coop_kernel<16><<<grid,32>>>(di,n,dout,scratch);break;
            case 32:argon_coop_kernel<32><<<grid,32>>>(di,n,dout,scratch);break;
            }
            status=translate(cudaGetLastError());
            if(status==RINHASH_OK)status=translate(cudaDeviceSynchronize());
        }
        if(status==RINHASH_OK)status=translate(cudaMemcpy(staged+offset*32,dout,n*32,cudaMemcpyDeviceToHost));
        offset+=n;
    }
    if(scratch){
        e=cudaMemset(scratch,0,scratch_bytes);if(status==RINHASH_OK)status=translate(e);
        e=cudaDeviceSynchronize();if(status==RINHASH_OK)status=translate(e);
        e=cudaFree(scratch);if(status==RINHASH_OK)status=translate(e);
    }
    if(dout){e=cudaFree(dout);if(status==RINHASH_OK)status=translate(e);}
    if(di){e=cudaFree(di);if(status==RINHASH_OK)status=translate(e);}
    e=cudaSetDevice(previous);if(status==RINHASH_OK)status=translate(e);
    if(status==RINHASH_OK)memcpy(out,staged,count*32);
    free(staged);
    return status;
}

extern "C" rinhash_status rh_cuda_argon2d_test_batch(const uint8_t *input,size_t count,uint8_t *out){
    return rh_cuda_argon2d_test_batch_width(input,count,out,1);
}

extern "C" rinhash_status rh_cuda_argon2d_test_batch_width(const uint8_t *input,size_t count,uint8_t *out,unsigned width){
    return argon_test_batch(input,count,out,width,false);
}
extern "C" rinhash_status rh_cuda_argon2d_test_batch_shuffle16(const uint8_t *input,size_t count,uint8_t *out){
    return argon_test_batch(input,count,out,16,true);
}

extern "C" rinhash_status rh_cuda_argon2d_test_batch_shuffle16_v2(const uint8_t *input,size_t count,uint8_t *out){
    return argon_test_batch(input,count,out,16,2);
}
extern "C" rinhash_status rh_cuda_argon2d_test_batch_swizzle16(const uint8_t *input,size_t count,uint8_t *out){
    return argon_test_batch(input,count,out,16,3);
}

extern "C" rinhash_status rh_cuda_argon2d_test_batch_direct16(const uint8_t *input,size_t count,uint8_t *out){
    return argon_test_batch(input,count,out,16,4);
}
extern "C" rinhash_status rh_cuda_argon2d_test_batch_swizzle_direct16(const uint8_t *input,size_t count,uint8_t *out){
    return argon_test_batch(input,count,out,16,5);
}
