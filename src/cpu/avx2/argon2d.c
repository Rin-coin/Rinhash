/* Four-way BlaMka G operations using AVX2. */
#include "internal.h"
#include <immintrin.h>
#include <string.h>
#define ROTR64(x,n) _mm256_or_si256(_mm256_srli_epi64((x),(n)),_mm256_slli_epi64((x),64-(n)))
static inline __m256i add(__m256i a,__m256i b) {
    return _mm256_add_epi64(_mm256_add_epi64(a,b),_mm256_slli_epi64(_mm256_mul_epu32(a,b),1));
}
static inline void g4(__m256i *a,__m256i *b,__m256i *c,__m256i *d) {
    *a=add(*a,*b);*d=ROTR64(_mm256_xor_si256(*d,*a),32);
    *c=add(*c,*d);*b=ROTR64(_mm256_xor_si256(*b,*c),24);
    *a=add(*a,*b);*d=ROTR64(_mm256_xor_si256(*d,*a),16);
    *c=add(*c,*d);*b=ROTR64(_mm256_xor_si256(*b,*c),63);
}
void rh_argon_permute_avx2(uint64_t v[16]) {
    __m256i a,b,c,d;
    memcpy(&a,v,32);memcpy(&b,v+4,32);memcpy(&c,v+8,32);memcpy(&d,v+12,32);
    g4(&a,&b,&c,&d);
    b=_mm256_permute4x64_epi64(b,_MM_SHUFFLE(0,3,2,1));
    c=_mm256_permute4x64_epi64(c,_MM_SHUFFLE(1,0,3,2));
    d=_mm256_permute4x64_epi64(d,_MM_SHUFFLE(2,1,0,3));
    g4(&a,&b,&c,&d);
    b=_mm256_permute4x64_epi64(b,_MM_SHUFFLE(2,1,0,3));
    c=_mm256_permute4x64_epi64(c,_MM_SHUFFLE(1,0,3,2));
    d=_mm256_permute4x64_epi64(d,_MM_SHUFFLE(0,3,2,1));
    memcpy(v,&a,32);memcpy(v+4,&b,32);memcpy(v+8,&c,32);memcpy(v+12,&d,32);
}
