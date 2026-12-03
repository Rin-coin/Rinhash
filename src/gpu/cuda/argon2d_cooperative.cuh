#ifndef RINHASH_CUDA_ARGON2D_COOPERATIVE_CUH
#define RINHASH_CUDA_ARGON2D_COOPERATIVE_CUH
#include "argon2d.cuh"
namespace rh_cuda { namespace a2 {
/* One group per independent hash, width divides a warp. A private shared
 * block is used for the permutation. Each G owns four distinct words.
 * Full group participates in each barrier, including partial batch tails
 * (entire groups outside count return before entering this function).
 * The logical Argon2 lane count remains one. */
/* Experimental bijective row-dependent XOR swizzle. Keep logical
 * scratch layout unchanged; only the temporary permutation block changes.
 * Not claimed bank-conflict-free: 64-bit words span two 32-bit banks. */
template<bool Swizzle> static __device__ __forceinline__ unsigned perm_slot(unsigned i){
    return Swizzle ? (i ^ ((i>>4)&7u)) : i;
}
template<unsigned W,bool Swizzle=false> static __device__ __forceinline__ void coop_fill(
    const block *prev,const block *ref,block *dst,bool xor_old,block *z,
    unsigned lane,unsigned mask){
    for(unsigned i=lane;i<128;i+=W)z->w[perm_slot<Swizzle>(i)]=prev->w[i]^ref->w[i];
    __syncwarp(mask);
    for(unsigned phase=0;phase<4;phase++){
        for(unsigned task=lane;task<32;task+=W){
            unsigned group=task/4,k=task%4;
            unsigned a=k,b=4+k,c=8+k,d=12+k;
            if(phase&1){b=4+(k+1)%4;c=8+(k+2)%4;d=12+(k+3)%4;}
            if(phase<2){
                a+=16*group;b+=16*group;c+=16*group;d+=16*group;
            }else{
                a=16*(a/2)+2*group+a%2;
                b=16*(b/2)+2*group+b%2;
                c=16*(c/2)+2*group+c%2;
                d=16*(d/2)+2*group+d%2;
            }
            uint64_t va=z->w[perm_slot<Swizzle>(a)],vb=z->w[perm_slot<Swizzle>(b)],vc=z->w[perm_slot<Swizzle>(c)],vd=z->w[perm_slot<Swizzle>(d)];
            g(&va,&vb,&vc,&vd);
            z->w[perm_slot<Swizzle>(a)]=va;z->w[perm_slot<Swizzle>(b)]=vb;z->w[perm_slot<Swizzle>(c)]=vc;z->w[perm_slot<Swizzle>(d)]=vd;
        }
        __syncwarp(mask);
    }
    for(unsigned i=lane;i<128;i+=W){
        uint64_t v=z->w[perm_slot<Swizzle>(i)]^prev->w[i]^ref->w[i];
        if(xor_old)v^=dst->w[i];
        dst->w[i]=v;
    }
    __syncwarp(mask);
}
/* Keep initialization/finalization out of the cooperative fill body.
 * Leader-only H' still has local arrays; later versions can parallelize it. */
static __device__ __noinline__ void coop_init(const uint8_t *input,block *memory){
    const uint8_t salt[11]={'R','i','n','C','o','i','n','S','a','l','t'};
    uint8_t params[83],seed[72],bytes[1024];
    uint8_t *p=params;
    put32(&p,1);put32(&p,32);put32(&p,64);put32(&p,2);
    put32(&p,0x13);put32(&p,0);
    put32(&p,32);for(unsigned i=0;i<32;i++)*p++=input[i];
    put32(&p,11);for(unsigned i=0;i<11;i++)*p++=salt[i];
    put32(&p,0);put32(&p,0);
    b2::hash(params,sizeof params,seed,64);
    for(unsigned i=0;i<2;i++){
        p=seed+64;put32(&p,i);put32(&p,0);
        b2::hprime(seed,sizeof seed,bytes,sizeof bytes);
        for(unsigned j=0;j<128;j++)memory[i].w[j]=load64(bytes+8*j);
    }
}
static __device__ __noinline__ void coop_final(const block *memory,uint8_t *out){
    uint8_t bytes[1024];
    for(unsigned j=0;j<128;j++)store64(bytes+8*j,memory[63].w[j]);
    b2::hprime(bytes,sizeof bytes,out,32);
}
/* Direct H-prime output/input over the little-endian CUDA scratch block
 * representation. uint8_t is unsigned char on CUDA; byte aliasing is
 * valid, and the original logical word layout is unchanged.
 * Preserve baseline helpers for controlled comparisons. */
static __device__ __noinline__ void coop_init_direct(const uint8_t *input,block *memory){
    static_assert(sizeof(block)==1024,"Argon2 block layout");
    const uint8_t salt[11]={'R','i','n','C','o','i','n','S','a','l','t'};
    uint8_t params[83],seed[72];
    uint8_t *p=params;
    put32(&p,1);put32(&p,32);put32(&p,64);put32(&p,2);
    put32(&p,0x13);put32(&p,0);
    put32(&p,32);for(unsigned i=0;i<32;i++)*p++=input[i];
    put32(&p,11);for(unsigned i=0;i<11;i++)*p++=salt[i];
    put32(&p,0);put32(&p,0);
    b2::hash(params,sizeof params,seed,64);
    for(unsigned i=0;i<2;i++){
        p=seed+64;put32(&p,i);put32(&p,0);
        b2::hprime(seed,sizeof seed,reinterpret_cast<uint8_t*>(memory+i),sizeof(block));
    }
}
static __device__ __noinline__ void coop_final_direct(const block *memory,uint8_t *out){
    b2::hprime(reinterpret_cast<const uint8_t*>(memory+63),sizeof(block),out,32);
}
template<unsigned W,bool Swizzle=false,bool Direct=false> static __device__ __forceinline__ void coop_hash32(
    const uint8_t *input,uint8_t *out,block *memory,block *z){
    static_assert(W==4||W==8||W==16||W==32,"invalid cooperative width");
    const unsigned lane=threadIdx.x%W;
    const unsigned base=(threadIdx.x%32)/W*W;
    const unsigned mask=(0xffffffffu>>(32-W))<<base;
    if(lane==0){if(Direct)coop_init_direct(input,memory);else coop_init(input,memory);}
    __syncwarp(mask);
    for(unsigned pass=0;pass<2;pass++)for(unsigned slice=0;slice<4;slice++){
        unsigned first=pass==0&&slice==0?2:0;
        for(unsigned i=first;i<16;i++){
            unsigned current=slice*16+i,prev=(current+63)%64;
            uint32_t j1=lane==0?(uint32_t)memory[prev].w[0]:0;
            j1=__shfl_sync(mask,j1,0,W);
            unsigned ref=reference_index(pass,slice,i,j1);
            coop_fill<W,Swizzle>(memory+prev,memory+ref,memory+current,pass!=0,z,lane,mask);
        }
    }
    if(lane==0){if(Direct)coop_final_direct(memory,out);else coop_final(memory,out);}
    __syncwarp(mask);
}
} }
#endif
