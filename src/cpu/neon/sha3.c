/* Two independent Keccak states in AArch64 NEON 64-bit lanes. */
#include "internal.h"
#include <arm_neon.h>
#include <string.h>
static const uint64_t rc[24]={
 UINT64_C(0x0000000000000001),UINT64_C(0x0000000000008082),UINT64_C(0x800000000000808a),UINT64_C(0x8000000080008000),
 UINT64_C(0x000000000000808b),UINT64_C(0x0000000080000001),UINT64_C(0x8000000080008081),UINT64_C(0x8000000000008009),
 UINT64_C(0x000000000000008a),UINT64_C(0x0000000000000088),UINT64_C(0x0000000080008009),UINT64_C(0x000000008000000a),
 UINT64_C(0x000000008000808b),UINT64_C(0x800000000000008b),UINT64_C(0x8000000000008089),UINT64_C(0x8000000000008003),
 UINT64_C(0x8000000000008002),UINT64_C(0x8000000000000080),UINT64_C(0x000000000000800a),UINT64_C(0x800000008000000a),
 UINT64_C(0x8000000080008081),UINT64_C(0x8000000000008080),UINT64_C(0x0000000080000001),UINT64_C(0x8000000080008008)};
static const unsigned rho[25]={0,1,62,28,27,36,44,6,55,20,3,10,43,25,39,41,45,15,21,8,18,2,61,56,14};

static uint64x2_t rol(uint64x2_t x,unsigned n) {
    if(!n)return x;
    return vorrq_u64(vshlq_u64(x,vdupq_n_s64((int64_t)n)),vshlq_u64(x,vdupq_n_s64((int64_t)n-64)));
}
static uint64x2_t broadcast(uint64_t x) {
    return vdupq_n_u64(x);
}
static void permute(uint64x2_t a[25]) {
    for(unsigned r=0;r<24;r++){
        uint64x2_t c[5],d[5],b[25];
        for(unsigned x=0;x<5;x++) {
            c[x]=a[x];for(unsigned y=1;y<5;y++)c[x]=veorq_u64(c[x],a[x+5*y]);
        }
        for(unsigned x=0;x<5;x++)d[x]=veorq_u64(c[(x+4)%5],rol(c[(x+1)%5],1));
        for(unsigned y=0;y<5;y++)for(unsigned x=0;x<5;x++)a[x+5*y]=veorq_u64(a[x+5*y],d[x]);
        for(unsigned y=0;y<5;y++)for(unsigned x=0;x<5;x++)b[y+5*((2*x+3*y)%5)]=rol(a[x+5*y],rho[x+5*y]);
        for(unsigned y=0;y<5;y++)for(unsigned x=0;x<5;x++)a[x+5*y]=veorq_u64(b[x+5*y],vbicq_u64(b[(x+2)%5+5*y],b[(x+1)%5+5*y]));
        a[0]=veorq_u64(a[0],broadcast(rc[r]));
    }
}
int rh_sha3_neon_group(const uint8_t *input,size_t count,uint8_t *out) {
    if(!input||!out||count==0||count>2)return 0;
    uint64x2_t a[25];uint64_t lanes[2];
    for(unsigned i=0;i<25;i++)a[i]=vdupq_n_u64(0);
    for(unsigned w=0;w<4;w++){
        lanes[0]=lanes[1]=0;
        for(size_t j=0;j<count;j++)for(unsigned k=0;k<8;k++)lanes[j]|=(uint64_t)input[j*32+w*8+k]<<(8*k);
        a[w]=vld1q_u64(lanes);
    }
    a[4]=broadcast(UINT64_C(0x06));a[16]=broadcast(UINT64_C(0x8000000000000000));
    permute(a);
    for(unsigned w=0;w<4;w++){
        vst1q_u64(lanes,a[w]);
        for(size_t j=0;j<count;j++)for(unsigned k=0;k<8;k++)out[j*32+w*8+k]=(uint8_t)(lanes[j]>>(8*k));
    }
    return 1;
}
