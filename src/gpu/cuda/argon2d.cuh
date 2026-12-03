#ifndef RINHASH_CUDA_ARGON2D_CUH
#define RINHASH_CUDA_ARGON2D_CUH
#include "blake2b.cuh"
namespace rh_cuda { namespace a2 {
typedef struct { uint64_t w[128]; } block;
static __device__ __forceinline__ uint64_t load64(const uint8_t *p) {
    uint64_t x=0; for(unsigned i=0;i<8;i++) x|=(uint64_t)p[i]<<(8*i); return x;
}
static __device__ __forceinline__ void store64(uint8_t *p,uint64_t x) {
    for(unsigned i=0;i<8;i++) p[i]=(uint8_t)(x>>(8*i));
}
static __device__ __forceinline__ void put32(uint8_t **p,uint32_t x) {
    for(unsigned i=0;i<4;i++) (*p)[i]=(uint8_t)(x>>(8*i));
    *p+=4;
}
static __device__ __forceinline__ uint64_t rotr(uint64_t x,unsigned n) { return (x>>n)|(x<<(64-n)); }
static __device__ __forceinline__ uint64_t blamka(uint64_t a,uint64_t b) {
    return a+b+UINT64_C(2)*(uint64_t)(uint32_t)a*(uint64_t)(uint32_t)b;
}
static __device__ __forceinline__ void g(uint64_t *a,uint64_t *b,uint64_t *c,uint64_t *d) {
    *a=blamka(*a,*b); *d=rotr(*d^*a,32);
    *c=blamka(*c,*d); *b=rotr(*b^*c,24);
    *a=blamka(*a,*b); *d=rotr(*d^*a,16);
    *c=blamka(*c,*d); *b=rotr(*b^*c,63);
}
static __device__ __forceinline__ void permute(uint64_t v[16]) {
    g(v,v+4,v+8,v+12);g(v+1,v+5,v+9,v+13);
    g(v+2,v+6,v+10,v+14);g(v+3,v+7,v+11,v+15);
    g(v,v+5,v+10,v+15);g(v+1,v+6,v+11,v+12);
    g(v+2,v+7,v+8,v+13);g(v+3,v+4,v+9,v+14);
}

static_assert(sizeof(block)==1024,"Argon2 block must be 1024 bytes");
static __device__ __forceinline__ void fill(const block *prev,const block *ref,block *dst,bool xor_old){
    block z;
    for(unsigned i=0;i<128;i++)z.w[i]=prev->w[i]^ref->w[i];
    for(unsigned i=0;i<8;i++)permute(z.w+16*i);
    for(unsigned i=0;i<8;i++){
        uint64_t col[16];
        for(unsigned j=0;j<8;j++){col[2*j]=z.w[16*j+2*i];col[2*j+1]=z.w[16*j+2*i+1];}
        permute(col);
        for(unsigned j=0;j<8;j++){z.w[16*j+2*i]=col[2*j];z.w[16*j+2*i+1]=col[2*j+1];}
    }
    /* The destination cannot alias either source under the fixed indexing rule. */
    for(unsigned i=0;i<128;i++){
        uint64_t x=z.w[i]^prev->w[i]^ref->w[i];
        if(xor_old)x^=dst->w[i];
        dst->w[i]=x;
    }
}
static __device__ __forceinline__ unsigned reference_index(unsigned pass,unsigned slice,unsigned index,uint32_t j1) {
    /* One lane, 64 blocks, four slices, 16 blocks per segment. */
    uint32_t area=pass==0 ? slice*16+index-1 : 48+index-1;
    uint32_t start=pass==0 ? 0 : ((slice+1)*16)%64;
    uint64_t x=((uint64_t)j1*j1)>>32;
    uint32_t relative=area-1-(uint32_t)(((uint64_t)area*x)>>32);
    return (start+relative)%64;
}

static __device__ __forceinline__ void hash32(const uint8_t input[32],uint8_t out[32],block *memory){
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
    for(unsigned pass=0;pass<2;pass++)for(unsigned slice=0;slice<4;slice++){
        unsigned first=pass==0&&slice==0?2:0;
        for(unsigned i=first;i<16;i++){
            unsigned current=slice*16+i,prev=(current+63)%64;
            unsigned ref=reference_index(pass,slice,i,(uint32_t)memory[prev].w[0]);
            fill(memory+prev,memory+ref,memory+current,pass!=0);
        }
    }
    for(unsigned j=0;j<128;j++)store64(bytes+8*j,memory[63].w[j]);
    b2::hprime(bytes,sizeof bytes,out,32);
}
} }
#endif
