#include "internal.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d\n",__LINE__);return 1;}}while(0)
static int baseline(const uint8_t input[32],uint8_t out[32]){
    if(rh_sha3_oracle_available())return rh_sha3_oracle(input,out);
    return rh_sha3_native(input,out);
}
int main(void){
    uint8_t input[19*32],expected[19*32],actual[19*32];
    for(size_t i=0;i<sizeof input;i++)input[i]=(uint8_t)(i*31+i/32);
    for(size_t i=0;i<19;i++)CHECK(baseline(input+i*32,expected+i*32));
    const rinhash_backend backends[]={RINHASH_BACKEND_AUTO,RINHASH_BACKEND_CPU_SCALAR,RINHASH_BACKEND_CPU_SSE2,RINHASH_BACKEND_CPU_AVX2,RINHASH_BACKEND_CPU_AVX512,RINHASH_BACKEND_CPU_NEON};
    for(size_t j=0;j<sizeof backends/sizeof backends[0];j++){
        rinhash_backend b=backends[j],r=b==RINHASH_BACKEND_AUTO?rinhash_cpu_preferred_backend():b;
        size_t width=1;
        if(rinhash_backend_available(r)){
#ifdef RINHASH_TEST_SHA3_SSE2
            if(r==RINHASH_BACKEND_CPU_SSE2)width=2;
#endif
#ifdef RINHASH_TEST_SHA3_AVX2
            if(r==RINHASH_BACKEND_CPU_AVX2)width=4;
#endif
#ifdef RINHASH_TEST_SHA3_AVX512
            if(r==RINHASH_BACKEND_CPU_AVX512)width=8;
#endif
#ifdef RINHASH_TEST_SHA3_NEON
            if(r==RINHASH_BACKEND_CPU_NEON)width=2;
#endif
        }
        CHECK(rh_sha3_group_width(b)==width);
        CHECK(rh_sha3_group_for_backend(b,NULL,0,NULL));
        for(size_t n=1;n<=19;n++){
            memset(actual,0xa5,sizeof actual);
            CHECK(rh_sha3_group_for_backend(b,input,n,actual));
            CHECK(memcmp(actual,expected,n*32)==0);
            for(size_t i=n*32;i<sizeof actual;i++)CHECK(actual[i]==0xa5);
            memcpy(actual,input,sizeof actual);
            CHECK(rh_sha3_group_for_backend(b,actual,n,actual));
            CHECK(memcmp(actual,expected,n*32)==0);
            CHECK(memcmp(actual+n*32,input+n*32,sizeof actual-n*32)==0);
        }
    }
    CHECK(!rh_sha3_group_for_backend(RINHASH_BACKEND_CUDA,input,1,actual));
    CHECK(!rh_sha3_group_for_backend(RINHASH_BACKEND_CPU_SCALAR,NULL,1,actual));
    CHECK(!rh_sha3_group_for_backend(RINHASH_BACKEND_CPU_SCALAR,input,SIZE_MAX/32+1,actual));
    return 0;
}
