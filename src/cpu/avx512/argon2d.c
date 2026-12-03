/* Two independent 16-word permutations, eight G operations per half-round. */
#include "internal.h"
#include <immintrin.h>
static inline __m512i add(__m512i a,__m512i b) {
    return _mm512_add_epi64(_mm512_add_epi64(a,b),_mm512_slli_epi64(_mm512_mul_epu32(a,b),1));
}
static inline void g8(__m512i *a,__m512i *b,__m512i *c,__m512i *d) {
    *a=add(*a,*b);*d=_mm512_ror_epi64(_mm512_xor_si512(*d,*a),32);
    *c=add(*c,*d);*b=_mm512_ror_epi64(_mm512_xor_si512(*b,*c),24);
    *a=add(*a,*b);*d=_mm512_ror_epi64(_mm512_xor_si512(*d,*a),16);
    *c=add(*c,*d);*b=_mm512_ror_epi64(_mm512_xor_si512(*b,*c),63);
}
static __m512i pack(const uint64_t *a,const uint64_t *b) {
    return _mm512_setr_epi64((long long)a[0],(long long)a[1],(long long)a[2],(long long)a[3],
                            (long long)b[0],(long long)b[1],(long long)b[2],(long long)b[3]);
}
static void unpack(uint64_t *a,uint64_t *b,__m512i x) {
    uint64_t lanes[8];_mm512_storeu_si512((void *)lanes,x);
    for(unsigned i=0;i<4;i++){a[i]=lanes[i];b[i]=lanes[i+4];}
}
void rh_argon_permute2_avx512(uint64_t x[16],uint64_t y[16]) {
    __m512i a=pack(x,y),b=pack(x+4,y+4),c=pack(x+8,y+8),d=pack(x+12,y+12);
    const __m512i left=_mm512_setr_epi64(1,2,3,0,5,6,7,4);
    const __m512i half=_mm512_setr_epi64(2,3,0,1,6,7,4,5);
    const __m512i right=_mm512_setr_epi64(3,0,1,2,7,4,5,6);
    g8(&a,&b,&c,&d);
    b=_mm512_permutexvar_epi64(left,b);c=_mm512_permutexvar_epi64(half,c);d=_mm512_permutexvar_epi64(right,d);
    g8(&a,&b,&c,&d);
    b=_mm512_permutexvar_epi64(right,b);c=_mm512_permutexvar_epi64(half,c);d=_mm512_permutexvar_epi64(left,d);
    unpack(x,y,a);unpack(x+4,y+4,b);unpack(x+8,y+8,c);unpack(x+12,y+12,d);
}
