#include "rinhash.h"
#include <stdio.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"line %d\n",__LINE__);return 1; } } while(0)
int main(void) {
    uint32_t a=rinhash_cpu_features(),b=rinhash_cpu_features();
    CHECK(a==b);
    CHECK((a & ~(RINHASH_CPU_FEATURE_SSE2|RINHASH_CPU_FEATURE_AVX2|RINHASH_CPU_FEATURE_AVX512F|RINHASH_CPU_FEATURE_NEON))==0);
#if defined(__x86_64__) || defined(_M_X64)
    CHECK(a & RINHASH_CPU_FEATURE_SSE2);
#elif defined(__aarch64__) || defined(_M_ARM64)
    CHECK(a & RINHASH_CPU_FEATURE_NEON);
#endif
    rinhash_backend preferred=RINHASH_BACKEND_CPU_SCALAR;
    if(rinhash_backend_available(RINHASH_BACKEND_CPU_NEON)) preferred=RINHASH_BACKEND_CPU_NEON;
    if(rinhash_backend_available(RINHASH_BACKEND_CPU_SSE2)) preferred=RINHASH_BACKEND_CPU_SSE2;
    if(rinhash_backend_available(RINHASH_BACKEND_CPU_AVX2)) preferred=RINHASH_BACKEND_CPU_AVX2;
    if(rinhash_backend_available(RINHASH_BACKEND_CPU_AVX512)) preferred=RINHASH_BACKEND_CPU_AVX512;
    CHECK(rinhash_cpu_preferred_backend()==preferred);
    CHECK(rinhash_backend_available(rinhash_cpu_preferred_backend()));
    if(rinhash_backend_available(RINHASH_BACKEND_CPU_AVX2)) CHECK(a & RINHASH_CPU_FEATURE_AVX2);
    if(rinhash_backend_available(RINHASH_BACKEND_CPU_AVX512)) CHECK(a & RINHASH_CPU_FEATURE_AVX512F);
    if(rinhash_backend_available(RINHASH_BACKEND_CPU_NEON)) CHECK(a & RINHASH_CPU_FEATURE_NEON);
    printf("CPU capability mask: 0x%lx\n",(unsigned long)a);
    return 0;
}
