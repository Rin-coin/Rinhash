/* Fixed 32-byte SHA3-256, FIPS 202. Lane numbering is x + 5*y. */
#ifndef RINHASH_CUDA_SHA3_CUH
#define RINHASH_CUDA_SHA3_CUH
#include <stdint.h>
#include <cuda_runtime.h>
namespace rh_cuda { namespace s3 {
static __device__ __constant__ uint64_t rc[24]={
 UINT64_C(0x0000000000000001),UINT64_C(0x0000000000008082),UINT64_C(0x800000000000808a),UINT64_C(0x8000000080008000),
 UINT64_C(0x000000000000808b),UINT64_C(0x0000000080000001),UINT64_C(0x8000000080008081),UINT64_C(0x8000000000008009),
 UINT64_C(0x000000000000008a),UINT64_C(0x0000000000000088),UINT64_C(0x0000000080008009),UINT64_C(0x000000008000000a),
 UINT64_C(0x000000008000808b),UINT64_C(0x800000000000008b),UINT64_C(0x8000000000008089),UINT64_C(0x8000000000008003),
 UINT64_C(0x8000000000008002),UINT64_C(0x8000000000000080),UINT64_C(0x000000000000800a),UINT64_C(0x800000008000000a),
 UINT64_C(0x8000000080008081),UINT64_C(0x8000000000008080),UINT64_C(0x0000000080000001),UINT64_C(0x8000000080008008)};
static __device__ __constant__ unsigned rho[25]={0,1,62,28,27,36,44,6,55,20,3,10,43,25,39,41,45,15,21,8,18,2,61,56,14};
static __device__ __forceinline__ uint64_t rol(uint64_t v,unsigned n){return n?((v<<n)|(v>>(64-n))):v;}
static __device__ __forceinline__ void keccak_f1600(uint64_t a[25]) {
    for(unsigned r=0;r<24;r++){
        uint64_t c[5],d[5],b[25];
        for(unsigned x=0;x<5;x++)c[x]=a[x]^a[x+5]^a[x+10]^a[x+15]^a[x+20];
        for(unsigned x=0;x<5;x++)d[x]=c[(x+4)%5]^rol(c[(x+1)%5],1);
        for(unsigned y=0;y<5;y++)for(unsigned x=0;x<5;x++)a[x+5*y]^=d[x];
        for(unsigned y=0;y<5;y++)for(unsigned x=0;x<5;x++)b[y+5*((2*x+3*y)%5)]=rol(a[x+5*y],rho[x+5*y]);
        for(unsigned y=0;y<5;y++)for(unsigned x=0;x<5;x++)a[x+5*y]=b[x+5*y]^((~b[(x+1)%5+5*y])&b[(x+2)%5+5*y]);
        a[0]^=rc[r];
    }
}
static __device__ __forceinline__ int hash32(const uint8_t input[32],uint8_t out[32]){
    if(!input||!out)return 0;
    uint64_t a[25]={0};
    for(unsigned i=0;i<32;i++)a[i/8]|=(uint64_t)input[i]<<(8*(i%8));
    /* SHA3 suffix 0x06 and final rate bit, rate=136 bytes. */
    a[4]=UINT64_C(0x06);
    a[16]=UINT64_C(0x8000000000000000);
    keccak_f1600(a);
    for(unsigned i=0;i<32;i++)out[i]=(uint8_t)(a[i/8]>>(8*(i%8)));
    return 1;
}

} }
#endif
