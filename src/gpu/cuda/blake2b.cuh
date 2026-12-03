/* Unkeyed BLAKE2b and Argon2 variable-length hash, RFC 7693 / RFC 9106. */
#ifndef RINHASH_CUDA_BLAKE2B_CUH
#define RINHASH_CUDA_BLAKE2B_CUH
#include <stdint.h>
#include <stddef.h>
#include <cuda_runtime.h>
namespace rh_cuda { namespace b2 {
static __device__ __constant__ uint64_t iv[8]={
 UINT64_C(0x6a09e667f3bcc908),UINT64_C(0xbb67ae8584caa73b),UINT64_C(0x3c6ef372fe94f82b),UINT64_C(0xa54ff53a5f1d36f1),
 UINT64_C(0x510e527fade682d1),UINT64_C(0x9b05688c2b3e6c1f),UINT64_C(0x1f83d9abfb41bd6b),UINT64_C(0x5be0cd19137e2179)};
static __device__ __constant__ uint8_t sigma[10][16]={
 {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15},
 {14,10,4,8,9,15,13,6,1,12,0,2,11,7,5,3},
 {11,8,12,0,5,2,15,13,10,14,3,6,7,1,9,4},
 {7,9,3,1,13,12,11,14,2,6,5,10,4,0,15,8},
 {9,0,5,7,2,4,10,15,14,1,11,12,6,8,3,13},
 {2,12,6,10,0,11,8,3,4,13,7,5,15,14,1,9},
 {12,5,1,15,14,13,4,10,0,7,6,3,9,2,8,11},
 {13,11,7,14,12,1,3,9,5,0,15,4,8,6,2,10},
 {6,15,14,9,11,3,0,8,12,2,13,7,1,4,10,5},
 {10,2,8,4,7,6,1,5,15,11,9,14,3,12,13,0}};
static __device__ __forceinline__ uint64_t rotr(uint64_t x,unsigned n){return (x>>n)|(x<<(64-n));}
static __device__ __forceinline__ uint64_t load64(const uint8_t *p){uint64_t x=0;for(unsigned i=0;i<8;i++)x|=(uint64_t)p[i]<<(8*i);return x;}
static __device__ __forceinline__ void mix(uint64_t v[16],unsigned a,unsigned b,unsigned c,unsigned d,uint64_t x,uint64_t y){
 v[a]+=v[b]+x;v[d]=rotr(v[d]^v[a],32);v[c]+=v[d];v[b]=rotr(v[b]^v[c],24);
 v[a]+=v[b]+y;v[d]=rotr(v[d]^v[a],16);v[c]+=v[d];v[b]=rotr(v[b]^v[c],63);
}
typedef struct {uint64_t h[8],lo,hi;uint8_t buf[128];size_t used;} state;
static __device__ __forceinline__ void compress(state *s,int last){
 uint64_t m[16],v[16];for(unsigned i=0;i<16;i++)m[i]=load64(s->buf+8*i);
 for(unsigned i=0;i<8;i++){v[i]=s->h[i];v[i+8]=iv[i];}v[12]^=s->lo;v[13]^=s->hi;if(last)v[14]=~v[14];
 for(unsigned r=0;r<12;r++){
  const uint8_t *p=sigma[r%10];
  mix(v,0,4,8,12,m[p[0]],m[p[1]]);mix(v,1,5,9,13,m[p[2]],m[p[3]]);
  mix(v,2,6,10,14,m[p[4]],m[p[5]]);mix(v,3,7,11,15,m[p[6]],m[p[7]]);
  mix(v,0,5,10,15,m[p[8]],m[p[9]]);mix(v,1,6,11,12,m[p[10]],m[p[11]]);
  mix(v,2,7,8,13,m[p[12]],m[p[13]]);mix(v,3,4,9,14,m[p[14]],m[p[15]]);
 }
 for(unsigned i=0;i<8;i++)s->h[i]^=v[i]^v[i+8];
}
static __device__ __forceinline__ void increment(state *s,size_t n){uint64_t old=s->lo;s->lo+=(uint64_t)n;s->hi+=(s->lo<old);}
static __device__ __forceinline__ void init(state *s,size_t n){s->lo=s->hi=0;s->used=0;for(unsigned i=0;i<8;i++)s->h[i]=iv[i];s->h[0]^=UINT64_C(0x01010000)|(uint64_t)n;}
static __device__ __forceinline__ void update(state *s,const uint8_t *p,size_t n){
 while(n){if(s->used==128){increment(s,128);compress(s,0);s->used=0;}
  size_t k=128-s->used;if(k>n)k=n;for(size_t i=0;i<k;i++)s->buf[s->used+i]=p[i];s->used+=k;p+=k;n-=k;}
}
static __device__ __forceinline__ void finish(state *s,uint8_t *out,size_t n){
 increment(s,s->used);for(size_t i=s->used;i<128;i++)s->buf[i]=0;compress(s,1);
 for(size_t i=0;i<n;i++)out[i]=(uint8_t)(s->h[i/8]>>(8*(i%8)));
}
static __device__ __forceinline__ int hash(const uint8_t *input,size_t len,uint8_t *out,size_t n){
 if(!out||!n||n>64||(!input&&len))return 0;
 state s;init(&s,n);update(&s,input,len);finish(&s,out,n);return 1;
}
static __device__ __forceinline__ int hprime(const uint8_t *input,size_t len,uint8_t *out,size_t n){
 if(!out||!n||n>UINT32_MAX||(!input&&len))return 0;
 uint8_t prefix[4],v[64];for(unsigned i=0;i<4;i++)prefix[i]=(uint8_t)((uint32_t)n>>(8*i));
 state s;init(&s,n<=64?n:64);update(&s,prefix,4);update(&s,input,len);
 if(n<=64){finish(&s,out,n);return 1;}
 finish(&s,v,64);for(unsigned i=0;i<32;i++)out[i]=v[i];out+=32;n-=32;
 while(n>64){hash(v,64,v,64);for(unsigned i=0;i<32;i++)out[i]=v[i];out+=32;n-=32;}
 return hash(v,64,out,n);
}

} } // namespace rh_cuda::b2
#endif
