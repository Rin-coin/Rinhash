#include "../backend.h"
#include "blake3.cuh"
#include "argon2d.cuh"
#include "argon2d_cooperative.cuh"
#include "argon2d_shuffle.cuh"
#include "sha3.cuh"
#include <string.h>
#include <new>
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
/* Per-group shared permutation block. Leader uses private first/second
 * digests; only the leader dereferences them in coop_hash32. */
template<unsigned W,bool Swizzle=false,bool Direct=false> static __global__ void pipeline_coop(const uint8_t *input,size_t n,uint8_t *out,rh_cuda::a2::block *scratch){
    extern __shared__ uint64_t work[];
    size_t i=((size_t)blockIdx.x*blockDim.x+threadIdx.x)/W;
    if(i>=n)return;
    unsigned lane=threadIdx.x%W;
    rh_cuda::a2::block *z=reinterpret_cast<rh_cuda::a2::block*>(work)+threadIdx.x/W;
    uint8_t first[32],second[32];
    if(lane==0)rh_cuda::blake3_80(input+i*80,first);
    rh_cuda::a2::coop_hash32<W,Swizzle,Direct>(first,second,scratch+i*64,z);
    if(lane==0)rh_cuda::s3::hash32(second,out+i*32);
}
template<bool V2=false> static __global__ void pipeline_shuffle16(const uint8_t *input,size_t n,uint8_t *out,rh_cuda::a2::block *scratch){
    size_t i=((size_t)blockIdx.x*blockDim.x+threadIdx.x)/16;
    if(i>=n)return;
    unsigned lane=threadIdx.x%16;
    uint8_t first[32],second[32];
    if(lane==0)rh_cuda::blake3_80(input+i*80,first);
    rh_cuda::a2::shuffle_hash32_16<V2>(first,second,scratch+i*64);
    if(lane==0)rh_cuda::s3::hash32(second,out+i*32);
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

namespace {
struct session_state {
    uint32_t index,block_threads,width;
    size_t shared_bytes;
    const void *kernel;
    size_t tile;
    cudaStream_t stream;
    uint8_t *di,*dout;
    rh_cuda::a2::block *scratch;
};
static const void *select_kernel(uint32_t w){
    switch(w){
    case 1:return reinterpret_cast<const void*>(pipeline);
    case 4:return reinterpret_cast<const void*>(pipeline_coop<4>);
    case 8:return reinterpret_cast<const void*>(pipeline_coop<8>);
    case 16:return reinterpret_cast<const void*>(pipeline_coop<16>);
    case 32:return reinterpret_cast<const void*>(pipeline_coop<32>);
    default:return nullptr;
    }
}
static cudaError_t launch(session_state *p,size_t n){
    unsigned grid=(unsigned)((n*p->width+p->block_threads-1)/p->block_threads);
    void *args[]={&p->di,&n,&p->dout,&p->scratch};
    return cudaLaunchKernel(p->kernel,dim3(grid),dim3(p->block_threads),args,p->shared_bytes,p->stream);
}
static void release(session_state *p,rinhash_status &s){
    if(p->stream){
        if(p->scratch)record(cudaMemsetAsync(p->scratch,0,p->tile*scratch_per_record,p->stream),s);
        record(cudaStreamSynchronize(p->stream),s);
    }
    if(p->scratch)record(cudaFree(p->scratch),s);
    if(p->dout)record(cudaFree(p->dout),s);
    if(p->di)record(cudaFree(p->di),s);
    if(p->stream)record(cudaStreamDestroy(p->stream),s);
}
}
extern "C" rinhash_status rh_cuda_session_create(uint32_t index,size_t max_batch,size_t tile_limit,uint32_t block_threads,uint32_t width,rinhash_gpu_permutation permutation,void **out){
    session_state *p=new(std::nothrow) session_state{};
    if(!p)return RINHASH_OUT_OF_MEMORY;
    p->index=index;p->block_threads=block_threads;p->width=width;
    switch(permutation){
    case RINHASH_GPU_PERMUTATION_SHARED:p->kernel=select_kernel(width);break;
    case RINHASH_GPU_PERMUTATION_SHUFFLE16:p->kernel=width==16?reinterpret_cast<const void*>(pipeline_shuffle16<false>):nullptr;break;
    case RINHASH_GPU_PERMUTATION_SHUFFLE16_V2:p->kernel=width==16?reinterpret_cast<const void*>(pipeline_shuffle16<true>):nullptr;break;
    case RINHASH_GPU_PERMUTATION_SWIZZLE16:p->kernel=width==16?reinterpret_cast<const void*>(pipeline_coop<16,true>):nullptr;break;
    case RINHASH_GPU_PERMUTATION_DIRECT16:p->kernel=width==16?reinterpret_cast<const void*>(pipeline_coop<16,false,true>):nullptr;break;
    case RINHASH_GPU_PERMUTATION_SWIZZLE_DIRECT16:p->kernel=width==16?reinterpret_cast<const void*>(pipeline_coop<16,true,true>):nullptr;break;
    default:break;
    }
    if(!p->kernel){delete p;return RINHASH_INVALID_ARGUMENT;}
    p->shared_bytes=(width==1||permutation==RINHASH_GPU_PERMUTATION_SHUFFLE16||permutation==RINHASH_GPU_PERMUTATION_SHUFFLE16_V2)?0:(block_threads/width)*sizeof(rh_cuda::a2::block);
    int previous=0;
    cudaError_t e=cudaGetDevice(&previous);
    if(e!=cudaSuccess){delete p;return translate(e);}
    e=cudaSetDevice((int)index);
    if(e!=cudaSuccess){delete p;return translate(e);}
    rinhash_status s=RINHASH_OK;
    size_t free_bytes=0,total_bytes=0;
    int resident=0;
    cudaFuncAttributes attr{};
    record(cudaFuncGetAttributes(&attr,p->kernel),s);
    if(s==RINHASH_OK&&(block_threads>(uint32_t)attr.maxThreadsPerBlock||
        p->shared_bytes>(size_t)attr.maxDynamicSharedSizeBytes))s=RINHASH_UNSUPPORTED_BACKEND;
    if(s==RINHASH_OK)record(cudaOccupancyMaxActiveBlocksPerMultiprocessor(&resident,p->kernel,(int)block_threads,p->shared_bytes),s);
    if(s==RINHASH_OK&&!resident)s=RINHASH_UNSUPPORTED_BACKEND;
    if(s==RINHASH_OK)record(cudaMemGetInfo(&free_bytes,&total_bytes),s);
    if(s==RINHASH_OK){
        size_t cap=tile_limit?tile_limit:max_tile;
        p->tile=(free_bytes/2)/bytes_per_record;
        if(p->tile>cap)p->tile=cap;
        if(p->tile>max_batch)p->tile=max_batch;
        if(!p->tile)s=RINHASH_OUT_OF_MEMORY;
    }
    if(s==RINHASH_OK)record(cudaStreamCreateWithFlags(&p->stream,cudaStreamNonBlocking),s);
    if(s==RINHASH_OK)record(cudaMalloc((void**)&p->di,p->tile*80),s);
    if(s==RINHASH_OK)record(cudaMalloc((void**)&p->dout,p->tile*32),s);
    if(s==RINHASH_OK)record(cudaMalloc((void**)&p->scratch,p->tile*scratch_per_record),s);
    if(s!=RINHASH_OK){
        release(p,s);record(cudaSetDevice(previous),s);delete p;return s;
    }
    e=cudaSetDevice(previous);
    if(e!=cudaSuccess){
        s=translate(e);
        if(cudaSetDevice((int)index)==cudaSuccess)release(p,s);
        record(cudaSetDevice(previous),s);delete p;return s;
    }
    *out=p;return RINHASH_OK;
}
extern "C" rinhash_status rh_cuda_session_compute(void *state,const uint8_t *input,size_t count,uint8_t *staged){
    session_state *p=static_cast<session_state*>(state);
    int previous=0;
    cudaError_t e=cudaGetDevice(&previous);
    if(e!=cudaSuccess)return translate(e);
    e=cudaSetDevice((int)p->index);
    if(e!=cudaSuccess)return translate(e);
    rinhash_status s=RINHASH_OK;
    for(size_t offset=0;offset<count&&s==RINHASH_OK;){
        size_t n=count-offset<p->tile?count-offset:p->tile;
        record(cudaMemcpyAsync(p->di,input+offset*80,n*80,cudaMemcpyHostToDevice,p->stream),s);
        if(s==RINHASH_OK){
            record(launch(p,n),s);
        }
        if(s==RINHASH_OK)record(cudaMemcpyAsync(staged+offset*32,p->dout,n*32,cudaMemcpyDeviceToHost,p->stream),s);
        record(cudaStreamSynchronize(p->stream),s);
        offset+=n;
    }
    record(cudaMemsetAsync(p->scratch,0,p->tile*scratch_per_record,p->stream),s);
    record(cudaStreamSynchronize(p->stream),s);
    record(cudaSetDevice(previous),s);
    return s;
}
extern "C" rinhash_status rh_cuda_session_destroy(void *state){
    session_state *p=static_cast<session_state*>(state);
    int previous=0;
    cudaError_t e=cudaGetDevice(&previous);
    rinhash_status s=translate(e);
    bool restore=e==cudaSuccess;
    e=cudaSetDevice((int)p->index);
    record(e,s);
    if(e==cudaSuccess)release(p,s);
    if(restore)record(cudaSetDevice(previous),s);
    delete p;return s;
}

extern "C" rinhash_status rh_cuda_session_get_info(void *state,rinhash_gpu_session_info *out){
    session_state *p=static_cast<session_state*>(state);
    int previous=0;
    cudaError_t e=cudaGetDevice(&previous);
    if(e!=cudaSuccess)return translate(e);
    e=cudaSetDevice((int)p->index);
    if(e!=cudaSuccess)return translate(e);
    rinhash_status s=RINHASH_OK;
    cudaFuncAttributes attr{};
    cudaDeviceProp prop{};
    int blocks=0;
    record(cudaFuncGetAttributes(&attr,p->kernel),s);
    if(s==RINHASH_OK)record(cudaGetDeviceProperties(&prop,(int)p->index),s);
    if(s==RINHASH_OK)record(cudaOccupancyMaxActiveBlocksPerMultiprocessor(&blocks,p->kernel,p->block_threads,p->shared_bytes),s);
    record(cudaSetDevice(previous),s);
    if(s==RINHASH_OK){
        rinhash_gpu_session_info tmp{};
        tmp.tile_capacity=p->tile;
        tmp.device_buffer_bytes=p->tile*bytes_per_record;
        tmp.local_bytes_per_thread=attr.localSizeBytes;
        tmp.static_shared_bytes_per_block=attr.sharedSizeBytes;
        tmp.registers_per_thread=(uint32_t)attr.numRegs;
        tmp.threads_per_block=p->block_threads;
        tmp.multiprocessors=(uint32_t)prop.multiProcessorCount;
        tmp.active_blocks_per_sm=(uint32_t)blocks;
        tmp.max_threads_per_sm=(uint32_t)prop.maxThreadsPerMultiProcessor;
        *out=tmp;
    }
    return s;
}
namespace {
static void elapsed(cudaEvent_t a,cudaEvent_t b,double &sum,rinhash_status &s){
    if(s!=RINHASH_OK)return;
    float ms=0;
    record(cudaEventElapsedTime(&ms,a,b),s);
    if(s==RINHASH_OK)sum+=(double)ms;
}
}
extern "C" rinhash_status rh_cuda_session_compute_profiled(void *state,const uint8_t *input,size_t count,uint8_t *staged,rinhash_gpu_profile *out){
    session_state *p=static_cast<session_state*>(state);
    int previous=0;
    cudaError_t e=cudaGetDevice(&previous);
    if(e!=cudaSuccess)return translate(e);
    e=cudaSetDevice((int)p->index);
    if(e!=cudaSuccess)return translate(e);
    rinhash_status s=RINHASH_OK;
    rinhash_gpu_profile tmp{};
    cudaEvent_t ev[4]={};
    for(unsigned j=0;j<4&&s==RINHASH_OK;j++)record(cudaEventCreate(&ev[j]),s);
    for(size_t offset=0;offset<count&&s==RINHASH_OK;){
        size_t n=count-offset<p->tile?count-offset:p->tile;
        record(cudaEventRecord(ev[0],p->stream),s);
        if(s==RINHASH_OK)record(cudaMemcpyAsync(p->di,input+offset*80,n*80,cudaMemcpyHostToDevice,p->stream),s);
        if(s==RINHASH_OK)record(cudaEventRecord(ev[1],p->stream),s);
        if(s==RINHASH_OK){
            record(launch(p,n),s);
        }
        if(s==RINHASH_OK)record(cudaEventRecord(ev[2],p->stream),s);
        if(s==RINHASH_OK)record(cudaMemcpyAsync(staged+offset*32,p->dout,n*32,cudaMemcpyDeviceToHost,p->stream),s);
        if(s==RINHASH_OK)record(cudaEventRecord(ev[3],p->stream),s);
        record(cudaStreamSynchronize(p->stream),s);
        elapsed(ev[0],ev[1],tmp.h2d_ms,s);
        elapsed(ev[1],ev[2],tmp.kernel_ms,s);
        elapsed(ev[2],ev[3],tmp.d2h_ms,s);
        tmp.tiles++;
        offset+=n;
    }
    if(s==RINHASH_OK)record(cudaEventRecord(ev[0],p->stream),s);
    record(cudaMemsetAsync(p->scratch,0,p->tile*scratch_per_record,p->stream),s);
    if(s==RINHASH_OK)record(cudaEventRecord(ev[1],p->stream),s);
    record(cudaStreamSynchronize(p->stream),s);
    elapsed(ev[0],ev[1],tmp.clear_ms,s);
    for(unsigned j=0;j<4;j++)if(ev[j])record(cudaEventDestroy(ev[j]),s);
    record(cudaSetDevice(previous),s);
    if(s==RINHASH_OK){tmp.hashes=count;*out=tmp;}
    return s;
}
