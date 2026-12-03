/* Two-way BlaMka G operations; SSE2 unsigned low-word multiplication. */
#include "internal.h"
#include <emmintrin.h>
#include <string.h>
#define ROTR64(x,n) _mm_or_si128(_mm_srli_epi64((x),(n)),_mm_slli_epi64((x),64-(n)))
static __m128i add(__m128i a,__m128i b) {
    __m128i product=_mm_mul_epu32(a,b);
    return _mm_add_epi64(_mm_add_epi64(a,b),_mm_slli_epi64(product,1));
}
static __m128i pair(const uint64_t *v,unsigned a,unsigned b) {
    uint64_t lanes[2]={v[a],v[b]};
    __m128i x; memcpy(&x,lanes,sizeof x); return x;
}
static void unpair(uint64_t *v,unsigned a,unsigned b,__m128i x) {
    uint64_t lanes[2];memcpy(lanes,&x,sizeof lanes);v[a]=lanes[0];v[b]=lanes[1];
}
static void g2(uint64_t *v,unsigned a,unsigned b,unsigned c,unsigned d,
               unsigned e,unsigned f,unsigned g,unsigned h) {
    __m128i A=pair(v,a,e),B=pair(v,b,f),C=pair(v,c,g),D=pair(v,d,h);
    A=add(A,B);D=ROTR64(_mm_xor_si128(D,A),32);
    C=add(C,D);B=ROTR64(_mm_xor_si128(B,C),24);
    A=add(A,B);D=ROTR64(_mm_xor_si128(D,A),16);
    C=add(C,D);B=ROTR64(_mm_xor_si128(B,C),63);
    unpair(v,a,e,A);unpair(v,b,f,B);unpair(v,c,g,C);unpair(v,d,h,D);
}
void rh_argon_permute_sse2(uint64_t v[16]) {
    g2(v,0,4,8,12,1,5,9,13);
    g2(v,2,6,10,14,3,7,11,15);
    g2(v,0,5,10,15,1,6,11,12);
    g2(v,2,7,8,13,3,4,9,14);
}
