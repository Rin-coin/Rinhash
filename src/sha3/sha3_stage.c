#include "internal.h"
#ifdef RINHASH_HAVE_OPENSSL
#include <openssl/evp.h>
#endif
int rh_sha3_oracle_available(void){
#ifdef RINHASH_HAVE_OPENSSL
    return 1;
#else
    return 0;
#endif
}
int rh_sha3_oracle(const uint8_t input[32], uint8_t out[32]) {
#ifdef RINHASH_HAVE_OPENSSL
    if(!input||!out)return 0;
    unsigned int len=0;
    return EVP_Digest(input, 32, out, &len, EVP_sha3_256(), NULL)==1 && len==32;
#else
    (void)input;(void)out;
    return 0;
#endif
}

int rh_sha3(const uint8_t input[32],uint8_t out[32]){
#ifdef RINHASH_USE_NATIVE_SHA3
    return rh_sha3_native(input,out);
#else
    return rh_sha3_oracle(input,out);
#endif
}

/* Keep backend selection in baseline code; SIMD entry requires runtime support. */
typedef int (*sha3_group_fn)(const uint8_t *,size_t,uint8_t *);
typedef struct {size_t width;sha3_group_fn fn;} sha3_plan;
static sha3_plan select_plan(rinhash_backend backend){
    sha3_plan p={1,NULL};
#ifdef RINHASH_USE_NATIVE_SHA3
    if(backend==RINHASH_BACKEND_AUTO)backend=rinhash_cpu_preferred_backend();
    switch(backend){
#if defined(RINHASH_HAVE_SSE2) && defined(RINHASH_USE_SHA3_SSE2)
    case RINHASH_BACKEND_CPU_SSE2:
        if(rinhash_backend_available(backend)){p.width=2;p.fn=rh_sha3_sse2_group;}
        break;
#endif
#if defined(RINHASH_HAVE_AVX2) && defined(RINHASH_USE_SHA3_AVX2)
    case RINHASH_BACKEND_CPU_AVX2:
        if(rinhash_backend_available(backend)){p.width=4;p.fn=rh_sha3_avx2_group;}
        break;
#endif
#if defined(RINHASH_HAVE_AVX512) && defined(RINHASH_USE_SHA3_AVX512)
    case RINHASH_BACKEND_CPU_AVX512:
        if(rinhash_backend_available(backend)){p.width=8;p.fn=rh_sha3_avx512_group;}
        break;
#endif
#if defined(RINHASH_HAVE_NEON) && defined(RINHASH_USE_SHA3_NEON)
    case RINHASH_BACKEND_CPU_NEON:
        if(rinhash_backend_available(backend)){p.width=2;p.fn=rh_sha3_neon_group;}
        break;
#endif
    default:break;
    }
#else
    (void)backend;
#endif
    return p;
}
size_t rh_sha3_group_width(rinhash_backend backend){return select_plan(backend).width;}
int rh_sha3_group_for_backend(rinhash_backend backend,const uint8_t *input,size_t count,uint8_t *out){
    if(backend<RINHASH_BACKEND_AUTO||backend>RINHASH_BACKEND_CPU_NEON||count>SIZE_MAX/32)return 0;
    if(!count)return 1;
    if(!input||!out)return 0;
    sha3_plan p=select_plan(backend);
    for(size_t i=0;i<count;){
        size_t n=count-i<p.width?count-i:p.width;
        if(p.fn){if(!p.fn(input+32*i,n,out+32*i))return 0;}
        else if(!rh_sha3(input+32*i,out+32*i))return 0;
        i+=n;
    }
    return 1;
}
