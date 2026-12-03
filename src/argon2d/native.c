/* Fixed RinHash v1 Argon2d, based on RFC 9106. */
#include "internal.h"
#include <stdlib.h>
#include <string.h>
typedef struct { uint64_t w[128]; } block;
static uint64_t load64(const uint8_t *p) {
    uint64_t x=0; for(unsigned i=0;i<8;i++) x|=(uint64_t)p[i]<<(8*i); return x;
}
static void store64(uint8_t *p,uint64_t x) {
    for(unsigned i=0;i<8;i++) p[i]=(uint8_t)(x>>(8*i));
}
static void put32(uint8_t **p,uint32_t x) {
    for(unsigned i=0;i<4;i++) (*p)[i]=(uint8_t)(x>>(8*i));
    *p+=4;
}
static uint64_t rotr(uint64_t x,unsigned n) { return (x>>n)|(x<<(64-n)); }
static uint64_t blamka(uint64_t a,uint64_t b) {
    return a+b+UINT64_C(2)*(uint64_t)(uint32_t)a*(uint64_t)(uint32_t)b;
}
static void g(uint64_t *a,uint64_t *b,uint64_t *c,uint64_t *d) {
    *a=blamka(*a,*b); *d=rotr(*d^*a,32);
    *c=blamka(*c,*d); *b=rotr(*b^*c,24);
    *a=blamka(*a,*b); *d=rotr(*d^*a,16);
    *c=blamka(*c,*d); *b=rotr(*b^*c,63);
}
void rh_argon_permute_scalar(uint64_t v[16]) {
    g(v,v+4,v+8,v+12);g(v+1,v+5,v+9,v+13);
    g(v+2,v+6,v+10,v+14);g(v+3,v+7,v+11,v+15);
    g(v,v+5,v+10,v+15);g(v+1,v+6,v+11,v+12);
    g(v+2,v+7,v+8,v+13);g(v+3,v+4,v+9,v+14);
}
static void fill(const block *prev,const block *ref,block *dst,int xor_old,rh_argon_permute_fn permute,rh_argon_permute2_fn pair) {
    block r,z;
    for(unsigned i=0;i<128;i++) r.w[i]=prev->w[i]^ref->w[i];
    z=r;
    if(pair) {
        for(unsigned i=0;i<8;i+=2) pair(z.w+16*i,z.w+16*(i+1));
        for(unsigned i=0;i<8;i+=2) {
            uint64_t a[16],b[16];
            for(unsigned j=0;j<8;j++) for(unsigned k=0;k<2;k++) {
                a[2*j+k]=z.w[16*j+2*i+k];
                b[2*j+k]=z.w[16*j+2*(i+1)+k];
            }
            pair(a,b);
            for(unsigned j=0;j<8;j++) for(unsigned k=0;k<2;k++) {
                z.w[16*j+2*i+k]=a[2*j+k];
                z.w[16*j+2*(i+1)+k]=b[2*j+k];
            }
        }
    } else {
    for(unsigned i=0;i<8;i++) permute(z.w+16*i);
    for(unsigned i=0;i<8;i++) {
        uint64_t col[16];
        for(unsigned j=0;j<8;j++) {col[2*j]=z.w[16*j+2*i];col[2*j+1]=z.w[16*j+2*i+1];}
        permute(col);
        for(unsigned j=0;j<8;j++) {z.w[16*j+2*i]=col[2*j];z.w[16*j+2*i+1]=col[2*j+1];}
    }
    }
    for(unsigned i=0;i<128;i++) {
        uint64_t x=r.w[i]^z.w[i];
        if(xor_old) x^=dst->w[i];
        dst->w[i]=x;
    }
}
static unsigned reference_index(unsigned pass,unsigned slice,unsigned index,uint32_t j1) {
    /* One lane, 64 blocks, four slices, 16 blocks per segment. */
    uint32_t area=pass==0 ? slice*16+index-1 : 48+index-1;
    uint32_t start=pass==0 ? 0 : ((slice+1)*16)%64;
    uint64_t x=((uint64_t)j1*j1)>>32;
    uint32_t relative=area-1-(uint32_t)(((uint64_t)area*x)>>32);
    return (start+relative)%64;
}
static int native_impl(const uint8_t input[32],uint8_t out[32],rh_argon_permute_fn permute,rh_argon_permute2_fn pair) {
    static const uint8_t salt[]="RinCoinSalt";
    uint8_t params[24+4+32+4+sizeof salt-1+8],seed[72],bytes[1024];
    uint8_t *p=params;
    if(!input||!out||(!permute&&!pair)) return 0;
    put32(&p,1);put32(&p,32);put32(&p,64);put32(&p,2);
    put32(&p,0x13);put32(&p,0);
    put32(&p,32);memcpy(p,input,32);p+=32;
    put32(&p,sizeof salt-1);memcpy(p,salt,sizeof salt-1);p+=sizeof salt-1;
    put32(&p,0);put32(&p,0);
    if(!rh_blake2b(params,sizeof params,seed,64)) {rh_secure_zero(params,sizeof params);rh_secure_zero(seed,sizeof seed);return 0;}
    block *memory=(block *)rh_argon_scratch_acquire(64*sizeof *memory);
    if(!memory) { rh_secure_zero(params,sizeof params); rh_secure_zero(seed,sizeof seed); return 0; }
    for(unsigned i=0;i<2;i++) {
        p=seed+64;put32(&p,i);put32(&p,0);
        if(!rh_argon_hprime(seed,sizeof seed,bytes,sizeof bytes)) {rh_argon_scratch_release((uint8_t *)memory,64*sizeof *memory);rh_secure_zero(seed,sizeof seed);rh_secure_zero(params,sizeof params);rh_secure_zero(bytes,sizeof bytes);return 0;}
        for(unsigned j=0;j<128;j++) memory[i].w[j]=load64(bytes+8*j);
    }
    for(unsigned pass=0;pass<2;pass++) for(unsigned slice=0;slice<4;slice++) {
        unsigned first=pass==0&&slice==0?2:0;
        for(unsigned i=first;i<16;i++) {
            unsigned current=slice*16+i,prev=(current+63)%64;
            unsigned ref=reference_index(pass,slice,i,(uint32_t)memory[prev].w[0]);
            fill(memory+prev,memory+ref,memory+current,pass!=0,permute,pair);
        }
    }
    for(unsigned j=0;j<128;j++) store64(bytes+8*j,memory[63].w[j]);
    int ok=rh_argon_hprime(bytes,sizeof bytes,out,32);
    rh_argon_scratch_release((uint8_t *)memory,64*sizeof *memory);
    rh_secure_zero(seed,sizeof seed);rh_secure_zero(bytes,sizeof bytes);rh_secure_zero(params,sizeof params);
    return ok;
}

int rh_argon2d_native_with_permute(const uint8_t input[32],uint8_t out[32],rh_argon_permute_fn permute) {
    return native_impl(input,out,permute,NULL);
}
int rh_argon2d_native_with_permute2(const uint8_t input[32],uint8_t out[32],rh_argon_permute2_fn pair) {
    return native_impl(input,out,NULL,pair);
}
rinhash_backend rh_argon2d_native_backend(rinhash_backend requested) {
    if(requested==RINHASH_BACKEND_AUTO) requested=rinhash_cpu_preferred_backend();
    /* Explicit requests never select another SIMD ISA. */
    switch(requested) {
#if defined(RINHASH_HAVE_AVX512) && defined(RINHASH_USE_ARGON2D_AVX512)
    case RINHASH_BACKEND_CPU_AVX512:
        if(rinhash_backend_available(requested)) return requested;
        break;
#endif
#if defined(RINHASH_HAVE_AVX2) && defined(RINHASH_USE_ARGON2D_AVX2)
    case RINHASH_BACKEND_CPU_AVX2:
        if(rinhash_backend_available(requested)) return requested;
        break;
#endif
#if defined(RINHASH_HAVE_SSE2) && defined(RINHASH_USE_ARGON2D_SSE2)
    case RINHASH_BACKEND_CPU_SSE2:
        if(rinhash_backend_available(requested)) return requested;
        break;
#endif
#if defined(RINHASH_HAVE_NEON) && defined(RINHASH_USE_ARGON2D_NEON)
    case RINHASH_BACKEND_CPU_NEON:
        if(rinhash_backend_available(requested)) return requested;
        break;
#endif
    default: break;
    }
    return RINHASH_BACKEND_CPU_SCALAR;
}
int rh_argon2d_native_for_backend(rinhash_backend backend,const uint8_t input[32],uint8_t out[32]) {
    switch(rh_argon2d_native_backend(backend)) {
#ifdef RINHASH_HAVE_AVX512
    case RINHASH_BACKEND_CPU_AVX512:
        return rh_argon2d_native_with_permute2(input,out,rh_argon_permute2_avx512);
#endif
#ifdef RINHASH_HAVE_AVX2
    case RINHASH_BACKEND_CPU_AVX2:
        return rh_argon2d_native_with_permute(input,out,rh_argon_permute_avx2);
#endif
#ifdef RINHASH_HAVE_SSE2
    case RINHASH_BACKEND_CPU_SSE2:
        return rh_argon2d_native_with_permute(input,out,rh_argon_permute_sse2);
#endif
#ifdef RINHASH_HAVE_NEON
    case RINHASH_BACKEND_CPU_NEON:
        return rh_argon2d_native_with_permute(input,out,rh_argon_permute_neon);
#endif
    default:
        return rh_argon2d_native_with_permute(input,out,rh_argon_permute_scalar);
    }
}
int rh_argon2d_native(const uint8_t input[32],uint8_t out[32]) {
    return rh_argon2d_native_for_backend(RINHASH_BACKEND_CPU_SCALAR,input,out);
}
