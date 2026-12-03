/* Two parallel 64-bit BlaMka G operations using AArch64 Advanced SIMD. */
#include "internal.h"
#include <arm_neon.h>
#define ROTR64(x,n) vorrq_u64(vshrq_n_u64((x),(n)),vshlq_n_u64((x),64-(n)))
static inline uint64x2_t add(uint64x2_t a,uint64x2_t b) {
    uint64x2_t product=vmull_u32(vmovn_u64(a),vmovn_u64(b));
    return vaddq_u64(vaddq_u64(a,b),vshlq_n_u64(product,1));
}
static inline uint64x2_t pack(const uint64_t *v,unsigned a,unsigned b) {
    uint64x2_t x=vdupq_n_u64(v[a]);return vsetq_lane_u64(v[b],x,1);
}
static inline void unpack(uint64_t *v,unsigned a,unsigned b,uint64x2_t x) {
    v[a]=vgetq_lane_u64(x,0);v[b]=vgetq_lane_u64(x,1);
}
static inline void g2(uint64_t *v,unsigned a,unsigned b,unsigned c,unsigned d,
                      unsigned e,unsigned f,unsigned g,unsigned h) {
    uint64x2_t A=pack(v,a,e),B=pack(v,b,f),C=pack(v,c,g),D=pack(v,d,h);
    A=add(A,B);D=ROTR64(veorq_u64(D,A),32);
    C=add(C,D);B=ROTR64(veorq_u64(B,C),24);
    A=add(A,B);D=ROTR64(veorq_u64(D,A),16);
    C=add(C,D);B=ROTR64(veorq_u64(B,C),63);
    unpack(v,a,e,A);unpack(v,b,f,B);unpack(v,c,g,C);unpack(v,d,h,D);
}
void rh_argon_permute_neon(uint64_t v[16]) {
    g2(v,0,4,8,12,1,5,9,13);
    g2(v,2,6,10,14,3,7,11,15);
    g2(v,0,5,10,15,1,6,11,12);
    g2(v,2,7,8,13,3,4,9,14);
}
