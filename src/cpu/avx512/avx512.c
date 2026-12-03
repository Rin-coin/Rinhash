/* Sixteen independent BLAKE3 fixed-header computations per vector. */
#include "internal.h"
#include <immintrin.h>
#include <string.h>
static const uint32_t iv[8]={0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u};
static const unsigned perm[16]={2,6,3,10,7,0,4,13,1,11,12,5,9,14,15,8};
static uint32_t load32(const uint8_t *p) {
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
#define ROR(x,n) _mm512_ror_epi32((x),(n))
static void g(__m512i s[16],unsigned a,unsigned b,unsigned c,unsigned d,__m512i x,__m512i y) {
    s[a]=_mm512_add_epi32(_mm512_add_epi32(s[a],s[b]),x);
    s[d]=ROR(_mm512_xor_si512(s[d],s[a]),16);
    s[c]=_mm512_add_epi32(s[c],s[d]);
    s[b]=ROR(_mm512_xor_si512(s[b],s[c]),12);
    s[a]=_mm512_add_epi32(_mm512_add_epi32(s[a],s[b]),y);
    s[d]=ROR(_mm512_xor_si512(s[d],s[a]),8);
    s[c]=_mm512_add_epi32(s[c],s[d]);
    s[b]=ROR(_mm512_xor_si512(s[b],s[c]),7);
}
static void compress(__m512i cv[8],__m512i m[16],unsigned len,unsigned flags) {
    __m512i s[16],next[16];
    for(unsigned i=0;i<8;i++) s[i]=cv[i];
    for(unsigned i=0;i<4;i++) s[i+8]=_mm512_set1_epi32((int)iv[i]);
    s[12]=s[13]=_mm512_setzero_si512();
    s[14]=_mm512_set1_epi32((int)len);s[15]=_mm512_set1_epi32((int)flags);
    for(unsigned r=0;r<7;r++) {
        g(s,0,4,8,12,m[0],m[1]);g(s,1,5,9,13,m[2],m[3]);
        g(s,2,6,10,14,m[4],m[5]);g(s,3,7,11,15,m[6],m[7]);
        g(s,0,5,10,15,m[8],m[9]);g(s,1,6,11,12,m[10],m[11]);
        g(s,2,7,8,13,m[12],m[13]);g(s,3,4,9,14,m[14],m[15]);
        for(unsigned i=0;i<16;i++) next[i]=m[perm[i]];
        memcpy(m,next,sizeof next);
    }
    for(unsigned i=0;i<8;i++) cv[i]=_mm512_xor_si512(s[i],s[i+8]);
}
rinhash_status rh_avx512_group(const uint8_t *input,size_t count,uint8_t *out) {
    __m512i cv[8],m[16];
    uint32_t lanes[16];
    uint8_t first[16][32];
    uint8_t second[16*32];
    if(count==0 || count>16) return RINHASH_INVALID_ARGUMENT;
    for(unsigned i=0;i<8;i++) cv[i]=_mm512_set1_epi32((int)iv[i]);
    for(unsigned block=0;block<2;block++) {
        unsigned words=block?4:16;
        for(unsigned w=0;w<16;w++) {
            for(unsigned j=0;j<16;j++) lanes[j]=(j<count && w<words)?load32(input+j*80+block*64+w*4):0;
            memcpy(&m[w],lanes,sizeof lanes);
        }
        compress(cv,m,block?16:64,block?10:1);
    }
    for(unsigned w=0;w<8;w++) {
        memcpy(lanes,&cv[w],sizeof lanes);
        for(unsigned j=0;j<count;j++)
            for(unsigned b=0;b<4;b++) first[j][w*4+b]=(uint8_t)(lanes[j]>>(8*b));
    }
    for(size_t j=0;j<count;j++) {
        if(!rh_argon2d_for_backend(RINHASH_BACKEND_CPU_AVX512,first[j],second+j*32)) return RINHASH_CRYPTO_ERROR;
    }
#if defined(RINHASH_USE_NATIVE_SHA3) && defined(RINHASH_USE_SHA3_AVX512)
    for(size_t j=0;j<count;j+=8) {
        size_t n=count-j<8?count-j:8;
        if(!rh_sha3_avx512_group(second+j*32,n,out+j*32)) return RINHASH_CRYPTO_ERROR;
    }
#else
    for(size_t j=0;j<count;j++) if(!rh_sha3(second+j*32,out+j*32)) return RINHASH_CRYPTO_ERROR;
#endif
    return RINHASH_OK;
}
