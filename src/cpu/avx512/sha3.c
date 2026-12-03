/* Eight independent Keccak states in AVX-512F 64-bit lanes. */
#include "internal.h"
#include <immintrin.h>
#include <string.h>
static const uint64_t rc[24]={
 UINT64_C(0x0000000000000001),UINT64_C(0x0000000000008082),UINT64_C(0x800000000000808a),UINT64_C(0x8000000080008000),
 UINT64_C(0x000000000000808b),UINT64_C(0x0000000080000001),UINT64_C(0x8000000080008081),UINT64_C(0x8000000000008009),
 UINT64_C(0x000000000000008a),UINT64_C(0x0000000000000088),UINT64_C(0x0000000080008009),UINT64_C(0x000000008000000a),
 UINT64_C(0x000000008000808b),UINT64_C(0x800000000000008b),UINT64_C(0x8000000000008089),UINT64_C(0x8000000000008003),
 UINT64_C(0x8000000000008002),UINT64_C(0x8000000000000080),UINT64_C(0x000000000000800a),UINT64_C(0x800000008000000a),
 UINT64_C(0x8000000080008081),UINT64_C(0x8000000000008080),UINT64_C(0x0000000080000001),UINT64_C(0x8000000080008008)};
static const unsigned rho[25]={0,1,62,28,27,36,44,6,55,20,3,10,43,25,39,41,45,15,21,8,18,2,61,56,14};

static __m512i rol(__m512i x,unsigned n) {
    if(!n)return x;
    return _mm512_rolv_epi64(x,_mm512_set1_epi64((long long)n));
}
static __m512i broadcast(uint64_t x) {
    uint64_t lanes[8]={x,x,x,x,x,x,x,x};__m512i v;memcpy(&v,lanes,sizeof v);return v;
}
static void permute(__m512i a[25]) {
    for(unsigned r=0;r<24;r++){
        __m512i c[5],d[5],b[25];
        for(unsigned x=0;x<5;x++) {
            c[x]=a[x];for(unsigned y=1;y<5;y++)c[x]=_mm512_xor_si512(c[x],a[x+5*y]);
        }
        for(unsigned x=0;x<5;x++)d[x]=_mm512_xor_si512(c[(x+4)%5],rol(c[(x+1)%5],1));
        for(unsigned y=0;y<5;y++)for(unsigned x=0;x<5;x++)a[x+5*y]=_mm512_xor_si512(a[x+5*y],d[x]);
        for(unsigned y=0;y<5;y++)for(unsigned x=0;x<5;x++)b[y+5*((2*x+3*y)%5)]=rol(a[x+5*y],rho[x+5*y]);
        for(unsigned y=0;y<5;y++)for(unsigned x=0;x<5;x++)a[x+5*y]=_mm512_xor_si512(b[x+5*y],_mm512_andnot_si512(b[(x+1)%5+5*y],b[(x+2)%5+5*y]));
        a[0]=_mm512_xor_si512(a[0],broadcast(rc[r]));
    }
}
int rh_sha3_avx512_group(const uint8_t *input,size_t count,uint8_t *out) {
    if(!input||!out||count==0||count>8)return 0;
    __m512i a[25];uint64_t lanes[8];
    for(unsigned i=0;i<25;i++)a[i]=_mm512_setzero_si512();
    for(unsigned w=0;w<4;w++){
        memset(lanes,0,sizeof lanes);
        for(size_t j=0;j<count;j++)for(unsigned k=0;k<8;k++)lanes[j]|=(uint64_t)input[j*32+w*8+k]<<(8*k);
        memcpy(&a[w],lanes,sizeof lanes);
    }
    a[4]=broadcast(UINT64_C(0x06));a[16]=broadcast(UINT64_C(0x8000000000000000));
    permute(a);
    for(unsigned w=0;w<4;w++){
        memcpy(lanes,&a[w],sizeof lanes);
        for(size_t j=0;j<count;j++)for(unsigned k=0;k<8;k++)out[j*32+w*8+k]=(uint8_t)(lanes[j]>>(8*k));
    }
    return 1;
}
