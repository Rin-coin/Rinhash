/* RinHash v1: fixed-length BLAKE3 compression using SSE2 row vectors. */
#include "internal.h"
#include <emmintrin.h>
#include <string.h>

static const uint32_t iv[8]={0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u};
static const unsigned perm[16]={2,6,3,10,7,0,4,13,1,11,12,5,9,14,15,8};
static uint32_t load32(const uint8_t *p) {
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
static void store32(uint8_t *p,uint32_t v) {
    for(unsigned i=0;i<4;i++) p[i]=(uint8_t)(v>>(8*i));
}
#define ROTR(x,n) _mm_or_si128(_mm_srli_epi32((x),(n)),_mm_slli_epi32((x),32-(n)))
static void g(__m128i *a,__m128i *b,__m128i *c,__m128i *d,__m128i x,__m128i y) {
    *a=_mm_add_epi32(_mm_add_epi32(*a,*b),x);
    *d=ROTR(_mm_xor_si128(*d,*a),16);
    *c=_mm_add_epi32(*c,*d);
    *b=ROTR(_mm_xor_si128(*b,*c),12);
    *a=_mm_add_epi32(_mm_add_epi32(*a,*b),y);
    *d=ROTR(_mm_xor_si128(*d,*a),8);
    *c=_mm_add_epi32(*c,*d);
    *b=ROTR(_mm_xor_si128(*b,*c),7);
}
static __m128i words(const uint32_t *m,unsigned i) {
    return _mm_setr_epi32((int)m[i],(int)m[i+2],(int)m[i+4],(int)m[i+6]);
}
static void compress(uint32_t cv[8],const uint8_t block[64],unsigned len,unsigned flags) {
    uint32_t m[16],next[16];
    for(unsigned i=0;i<16;i++) m[i]=load32(block+4*i);
    __m128i a,b,c,d;
    memcpy(&a,cv,16);memcpy(&b,cv+4,16);memcpy(&c,iv,16);
    d=_mm_setr_epi32(0,0,(int)len,(int)flags);
    for(unsigned r=0;r<7;r++) {
        g(&a,&b,&c,&d,words(m,0),words(m,1));
        b=_mm_shuffle_epi32(b,_MM_SHUFFLE(0,3,2,1));
        c=_mm_shuffle_epi32(c,_MM_SHUFFLE(1,0,3,2));
        d=_mm_shuffle_epi32(d,_MM_SHUFFLE(2,1,0,3));
        g(&a,&b,&c,&d,words(m,8),words(m,9));
        b=_mm_shuffle_epi32(b,_MM_SHUFFLE(2,1,0,3));
        c=_mm_shuffle_epi32(c,_MM_SHUFFLE(1,0,3,2));
        d=_mm_shuffle_epi32(d,_MM_SHUFFLE(0,3,2,1));
        for(unsigned i=0;i<16;i++) next[i]=m[perm[i]];
        memcpy(m,next,sizeof m);
    }
    a=_mm_xor_si128(a,c);b=_mm_xor_si128(b,d);
    memcpy(cv,&a,16);memcpy(cv+4,&b,16);
}
static int first_two_stages(const uint8_t input[80],uint8_t second[32]) {
    uint32_t cv[8];uint8_t tail[64]={0},first[32];
    memcpy(cv,iv,sizeof cv);
    compress(cv,input,64,1u); /* CHUNK_START */
    memcpy(tail,input+64,16);
    compress(cv,tail,16,2u|8u); /* CHUNK_END | ROOT */
    for(unsigned i=0;i<8;i++) store32(first+4*i,cv[i]);
    return rh_argon2d_for_backend(RINHASH_BACKEND_CPU_SSE2,first,second);
}
rinhash_status rh_sse2(const uint8_t input[80],uint8_t out[32]) {
    uint8_t second[32];
    if(!first_two_stages(input,second)||!rh_sha3(second,out))return RINHASH_CRYPTO_ERROR;
    return RINHASH_OK;
}
rinhash_status rh_sse2_group(const uint8_t *input,size_t count,uint8_t *out) {
    if(!input||!out||count==0||count>2)return RINHASH_INVALID_ARGUMENT;
    uint8_t second[64];
    for(size_t i=0;i<count;i++)if(!first_two_stages(input+80*i,second+32*i))return RINHASH_CRYPTO_ERROR;
#if defined(RINHASH_USE_NATIVE_SHA3) && defined(RINHASH_USE_SHA3_SSE2)
    if(!rh_sha3_sse2_group(second,count,out))return RINHASH_CRYPTO_ERROR;
#else
    for(size_t i=0;i<count;i++)if(!rh_sha3(second+32*i,out+32*i))return RINHASH_CRYPTO_ERROR;
#endif
    return RINHASH_OK;
}
