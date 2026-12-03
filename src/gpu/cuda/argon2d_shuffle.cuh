#ifndef RINHASH_CUDA_ARGON2D_SHUFFLE_CUH
#define RINHASH_CUDA_ARGON2D_SHUFFLE_CUH
#include "argon2d_cooperative.cuh"
namespace rh_cuda { namespace a2 {
/* Experimental 16-thread permutation. Each lane owns eight words
 * v[r] = logical word 16*r + lane. Transposition swaps the three
 * row bits with lane bits 1..3, preserving the low lane bit.
 * No shared permutation block; all exchanges remain inside a half warp. */
static __device__ __forceinline__ uint64_t shuffle16(unsigned mask,uint64_t x,unsigned src){
    uint32_t lo=__shfl_sync(mask,(uint32_t)x,src,16);
    uint32_t hi=__shfl_sync(mask,(uint32_t)(x>>32),src,16);
    return ((uint64_t)hi<<32)|lo;
}
static __device__ __forceinline__ void row_half(uint64_t &x,unsigned lane,unsigned mask,bool diagonal){
    /* Each column of a 4x4 G matrix contains one independent G.
     * Gather all four operands for that G, compute identically in
     * its four lanes, and retain only the lane's own output. */
    unsigned row=lane/4,k=lane%4;
    unsigned a=(k+4-(diagonal?row:0))%4;
    uint64_t va=shuffle16(mask,x,a);
    uint64_t vb=shuffle16(mask,x,4+(a+(diagonal?1:0))%4);
    uint64_t vc=shuffle16(mask,x,8+(a+(diagonal?2:0))%4);
    uint64_t vd=shuffle16(mask,x,12+(a+(diagonal?3:0))%4);
    g(&va,&vb,&vc,&vd);
    x=row==0?va:row==1?vb:row==2?vc:vd;
}
/* One arithmetic owner per G update. All lanes execute each shuffle
 * with the same mask; role predicates guard only arithmetic.
 * Diagonal mode maps G identity through the row offset. */
static __device__ __forceinline__ void row_half_v2(uint64_t &x,unsigned lane,unsigned mask,bool diagonal){
    const unsigned role=lane/4,k=lane%4;
    const unsigned a=(k+4-(diagonal?role:0))%4;
    const unsigned sa=a,sb=4+(a+(diagonal?1:0))%4;
    const unsigned sc=8+(a+(diagonal?2:0))%4,sd=12+(a+(diagonal?3:0))%4;
    uint64_t p=shuffle16(mask,x,sb);
    if(role==0)x=blamka(x,p);
    p=shuffle16(mask,x,sa);
    if(role==3)x=rotr(x^p,32);
    p=shuffle16(mask,x,sd);
    if(role==2)x=blamka(x,p);
    p=shuffle16(mask,x,sc);
    if(role==1)x=rotr(x^p,24);
    p=shuffle16(mask,x,sb);
    if(role==0)x=blamka(x,p);
    p=shuffle16(mask,x,sa);
    if(role==3)x=rotr(x^p,16);
    p=shuffle16(mask,x,sd);
    if(role==2)x=blamka(x,p);
    p=shuffle16(mask,x,sc);
    if(role==1)x=rotr(x^p,63);
}
template<unsigned B> static __device__ __forceinline__ void transpose_bit(uint64_t (&v)[8],unsigned lane,unsigned mask){
    /* Exchange matrix coordinates whose row/lane bit differ.
     * Each pair of registers is addressed at compile time after unroll.
     * Every lane executes the same shuffle calls. */
    const unsigned bit=1u<<B;
    const unsigned partner=lane^(bit<<1);
    const bool high=(lane&(bit<<1))!=0;
    #pragma unroll
    for(unsigned r=0;r<8;r++){
        if((r&bit)==0){
            uint64_t send=high?v[r]:v[r|bit];
            uint64_t recv=shuffle16(mask,send,partner);
            if(high)v[r]=recv;else v[r|bit]=recv;
        }
    }
}
static __device__ __forceinline__ void transpose16(uint64_t (&v)[8],unsigned lane,unsigned mask){
    transpose_bit<0>(v,lane,mask);
    transpose_bit<1>(v,lane,mask);
    transpose_bit<2>(v,lane,mask);
}
template<bool V2=false> static __device__ __forceinline__ void permute_rows16(uint64_t (&v)[8],unsigned lane,unsigned mask){
    #pragma unroll
    for(unsigned r=0;r<8;r++){
        if(V2){row_half_v2(v[r],lane,mask,false);row_half_v2(v[r],lane,mask,true);}
        else {row_half(v[r],lane,mask,false);row_half(v[r],lane,mask,true);}
    }
}
template<bool V2=false> static __device__ __forceinline__ void shuffle_fill16(const block *prev,const block *ref,block *dst,bool xor_old,unsigned lane,unsigned mask){
    uint64_t v[8];
    #pragma unroll
    for(unsigned r=0;r<8;r++)v[r]=prev->w[16*r+lane]^ref->w[16*r+lane];
    permute_rows16<V2>(v,lane,mask);
    transpose16(v,lane,mask);
    permute_rows16<V2>(v,lane,mask);
    transpose16(v,lane,mask);
    #pragma unroll
    for(unsigned r=0;r<8;r++){
        unsigned i=16*r+lane;
        uint64_t x=v[r]^prev->w[i]^ref->w[i];
        if(xor_old)x^=dst->w[i];
        dst->w[i]=x;
    }
    __syncwarp(mask);
}
template<bool V2=false> static __device__ __forceinline__ void shuffle_hash32_16(const uint8_t *input,uint8_t *out,block *memory){
    unsigned lane=threadIdx.x%16;
    unsigned mask=0xffffu<<((threadIdx.x%32)/16*16);
    if(lane==0)coop_init(input,memory);
    __syncwarp(mask);
    for(unsigned pass=0;pass<2;pass++)for(unsigned slice=0;slice<4;slice++){
        unsigned first=pass==0&&slice==0?2:0;
        for(unsigned i=first;i<16;i++){
            unsigned current=slice*16+i,prev=(current+63)%64;
            uint32_t j1=lane==0?(uint32_t)memory[prev].w[0]:0;
            j1=__shfl_sync(mask,j1,0,16);
            unsigned ref=reference_index(pass,slice,i,j1);
            shuffle_fill16<V2>(memory+prev,memory+ref,memory+current,pass!=0,lane,mask);
        }
    }
    if(lane==0)coop_final(memory,out);
    __syncwarp(mask);
}
} }
#endif
