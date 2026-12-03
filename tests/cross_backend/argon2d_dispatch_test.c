#include "internal.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"line %d\n",__LINE__);return 1;}}while(0)
static int baseline(const uint8_t input[32],uint8_t out[32]){
    if(rh_argon2d_oracle_available())return rh_argon2d_oracle(input,out);
    return rh_argon2d_native_with_permute(input,out,rh_argon_permute_scalar);
}
int main(void) {
    uint8_t input[32],expected[32],actual[32];
    const rinhash_backend backends[]={RINHASH_BACKEND_CPU_SCALAR,RINHASH_BACKEND_CPU_SSE2,RINHASH_BACKEND_CPU_AVX2,RINHASH_BACKEND_CPU_AVX512,RINHASH_BACKEND_CPU_NEON,RINHASH_BACKEND_AUTO};
    CHECK(rh_argon2d_native_backend(RINHASH_BACKEND_CPU_SCALAR)==RINHASH_BACKEND_CPU_SCALAR);
    for(size_t k=0;k<sizeof backends/sizeof backends[0];k++){
        rinhash_backend b=backends[k], resolved=b==RINHASH_BACKEND_AUTO?rinhash_cpu_preferred_backend():b;
        rinhash_backend want=RINHASH_BACKEND_CPU_SCALAR;
        if(rinhash_backend_available(resolved)){
#if defined(RINHASH_TEST_ARGON_SSE2)
            if(resolved==RINHASH_BACKEND_CPU_SSE2)want=resolved;
#endif
#if defined(RINHASH_TEST_ARGON_AVX2)
            if(resolved==RINHASH_BACKEND_CPU_AVX2)want=resolved;
#endif
#if defined(RINHASH_TEST_ARGON_AVX512)
            if(resolved==RINHASH_BACKEND_CPU_AVX512)want=resolved;
#endif
#if defined(RINHASH_TEST_ARGON_NEON)
            if(resolved==RINHASH_BACKEND_CPU_NEON)want=resolved;
#endif
        }
        CHECK(rh_argon2d_native_backend(b)==want);
        for(unsigned n=0;n<32;n++){
            for(unsigned i=0;i<32;i++)input[i]=(uint8_t)(n*17+i*31);
            CHECK(baseline(input,expected));
            CHECK(rh_argon2d_native_for_backend(b,input,actual));
            CHECK(memcmp(expected,actual,32)==0);
            CHECK(rh_argon2d_for_backend(b,input,actual));
            CHECK(memcmp(expected,actual,32)==0);
        }
    }
    return 0;
}
