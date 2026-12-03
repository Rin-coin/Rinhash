/* Four independent fixed-length BLAKE3 hashes using ARM Advanced SIMD. */
#include "internal.h"
#include <arm_neon.h>
#include <string.h>
static const uint32_t iv[8]={0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u};
static const unsigned perm[16]={2,6,3,10,7,0,4,13,1,11,12,5,9,14,15,8};
static uint32_t load32(const uint8_t *p) {
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
#define ROR(x,n) vorrq_u32(vshrq_n_u32((x),(n)),vshlq_n_u32((x),32-(n)))
static void g(uint32x4_t s[16],unsigned a,unsigned b,unsigned c,unsigned d,uint32x4_t x,uint32x4_t y) {
    s[a]=vaddq_u32(vaddq_u32(s[a],s[b]),x);
    s[d]=ROR(veorq_u32(s[d],s[a]),16);
    s[c]=vaddq_u32(s[c],s[d]);
    s[b]=ROR(veorq_u32(s[b],s[c]),12);
    s[a]=vaddq_u32(vaddq_u32(s[a],s[b]),y);
    s[d]=ROR(veorq_u32(s[d],s[a]),8);
    s[c]=vaddq_u32(s[c],s[d]);
    s[b]=ROR(veorq_u32(s[b],s[c]),7);
}
static void compress(uint32x4_t cv[8],uint32x4_t m[16],unsigned len,unsigned flags) {
    uint32x4_t s[16],next[16];
    for(unsigned i=0;i<8;i++) s[i]=cv[i];
    for(unsigned i=0;i<4;i++) s[i+8]=vdupq_n_u32(iv[i]);
    s[12]=s[13]=vdupq_n_u32(0);
    s[14]=vdupq_n_u32(len);s[15]=vdupq_n_u32(flags);
    for(unsigned r=0;r<7;r++) {
        g(s,0,4,8,12,m[0],m[1]);g(s,1,5,9,13,m[2],m[3]);
        g(s,2,6,10,14,m[4],m[5]);g(s,3,7,11,15,m[6],m[7]);
        g(s,0,5,10,15,m[8],m[9]);g(s,1,6,11,12,m[10],m[11]);
        g(s,2,7,8,13,m[12],m[13]);g(s,3,4,9,14,m[14],m[15]);
        for(unsigned i=0;i<16;i++) next[i]=m[perm[i]];
        memcpy(m,next,sizeof next);
    }
    for(unsigned i=0;i<8;i++) cv[i]=veorq_u32(s[i],s[i+8]);
}
rinhash_status rh_neon_group(const uint8_t *input,size_t count,uint8_t *out) {
    uint32x4_t cv[8],m[16];
    uint32_t lanes[4];
    uint8_t first[4][32];
    uint8_t second[4*32];
    if(count==0 || count>4) return RINHASH_INVALID_ARGUMENT;
    for(unsigned i=0;i<8;i++) cv[i]=vdupq_n_u32(iv[i]);
    for(unsigned block=0;block<2;block++) {
        unsigned words=block?4:16;
        for(unsigned w=0;w<16;w++) {
            for(unsigned j=0;j<4;j++) lanes[j]=(j<count && w<words)?load32(input+j*80+block*64+w*4):0;
            m[w]=vld1q_u32(lanes);
        }
        compress(cv,m,block?16:64,block?10:1);
    }
    for(unsigned w=0;w<8;w++) {
        vst1q_u32(lanes,cv[w]);
        for(unsigned j=0;j<count;j++)
            for(unsigned b=0;b<4;b++) first[j][w*4+b]=(uint8_t)(lanes[j]>>(8*b));
    }
    for(size_t j=0;j<count;j++) {
        if(!rh_argon2d_for_backend(RINHASH_BACKEND_CPU_NEON,first[j],second+j*32)) return RINHASH_CRYPTO_ERROR;
    }
#if defined(RINHASH_USE_NATIVE_SHA3) && defined(RINHASH_USE_SHA3_NEON)
    for(size_t j=0;j<count;j+=2) {
        size_t n=count-j<2?count-j:2;
        if(!rh_sha3_neon_group(second+j*32,n,out+j*32)) return RINHASH_CRYPTO_ERROR;
    }
#else
    for(size_t j=0;j<count;j++) if(!rh_sha3(second+j*32,out+j*32)) return RINHASH_CRYPTO_ERROR;
#endif
    return RINHASH_OK;
}
