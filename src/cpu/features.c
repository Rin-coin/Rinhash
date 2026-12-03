#include "rinhash.h"
#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
#include <intrin.h>
#elif (defined(__GNUC__) || defined(__clang__)) && (defined(__x86_64__) || defined(__i386__))
#include <cpuid.h>
#endif
#if defined(__linux__) && defined(__arm__) && !defined(__aarch64__)
#include <sys/auxv.h>
#include <asm/hwcap.h>
#endif
#if defined(_WIN32) && defined(_M_ARM)
#include <windows.h>
#endif

uint32_t rinhash_cpu_features(void) {
    uint32_t flags=0;
#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
    int r[4];
    __cpuid(r,0);
    unsigned max=(unsigned)r[0];
    if(max<1) return 0;
    __cpuid(r,1);
    if((unsigned)r[3] & (1u<<26)) flags |= RINHASH_CPU_FEATURE_SSE2;
    if(((unsigned)r[2] & ((1u<<27)|(1u<<28))) == ((1u<<27)|(1u<<28)) && max>=7) {
        unsigned __int64 xcr0=_xgetbv(0);
        __cpuidex(r,7,0);
        if((xcr0 & 6)==6 && ((unsigned)r[1] & (1u<<5))) flags |= RINHASH_CPU_FEATURE_AVX2;
        if((xcr0 & 0xe6)==0xe6 && ((unsigned)r[1] & (1u<<16))) flags |= RINHASH_CPU_FEATURE_AVX512F;
    }
#elif (defined(__GNUC__) || defined(__clang__)) && (defined(__x86_64__) || defined(__i386__))
    unsigned a,b,c,d;
    if(!__get_cpuid(1,&a,&b,&c,&d)) return 0;
    if(d & (1u<<26)) flags |= RINHASH_CPU_FEATURE_SSE2;
    if((c & ((1u<<27)|(1u<<28))) == ((1u<<27)|(1u<<28)) && __get_cpuid_max(0,0)>=7) {
        unsigned lo,hi;
        __asm__ volatile("xgetbv" : "=a"(lo),"=d"(hi) : "c"(0));
        __cpuid_count(7,0,a,b,c,d);
        if((lo & 6)==6 && (b & (1u<<5))) flags |= RINHASH_CPU_FEATURE_AVX2;
        if((lo & 0xe6)==0xe6 && (b & (1u<<16))) flags |= RINHASH_CPU_FEATURE_AVX512F;
    }
#elif defined(__aarch64__) || defined(_M_ARM64)
    /* Advanced SIMD is part of the supported AArch64 user-space ABI. */
    flags |= RINHASH_CPU_FEATURE_NEON;
#elif defined(__linux__) && defined(__arm__) && defined(HWCAP_NEON)
    if(getauxval(AT_HWCAP) & HWCAP_NEON) flags |= RINHASH_CPU_FEATURE_NEON;
#elif defined(_WIN32) && defined(_M_ARM) && defined(PF_ARM_NEON_INSTRUCTIONS_AVAILABLE)
    if(IsProcessorFeaturePresent(PF_ARM_NEON_INSTRUCTIONS_AVAILABLE)) flags |= RINHASH_CPU_FEATURE_NEON;
#endif
    return flags;
}

rinhash_backend rinhash_cpu_preferred_backend(void) {
    const uint32_t flags=rinhash_cpu_features();
    if((flags & RINHASH_CPU_FEATURE_AVX512F) && rinhash_backend_available(RINHASH_BACKEND_CPU_AVX512)) return RINHASH_BACKEND_CPU_AVX512;
    if((flags & RINHASH_CPU_FEATURE_AVX2) && rinhash_backend_available(RINHASH_BACKEND_CPU_AVX2)) return RINHASH_BACKEND_CPU_AVX2;
    if((flags & RINHASH_CPU_FEATURE_SSE2) && rinhash_backend_available(RINHASH_BACKEND_CPU_SSE2)) return RINHASH_BACKEND_CPU_SSE2;
    if((flags & RINHASH_CPU_FEATURE_NEON) && rinhash_backend_available(RINHASH_BACKEND_CPU_NEON)) return RINHASH_BACKEND_CPU_NEON;
    return RINHASH_BACKEND_CPU_SCALAR;
}
