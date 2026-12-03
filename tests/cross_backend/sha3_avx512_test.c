#include "internal.h"
#include <string.h>
#include <stdio.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d\n",__LINE__);return 1;}}while(0)
static int baseline(const uint8_t input[32],uint8_t out[32]){
    if(rh_sha3_oracle_available())return rh_sha3_oracle(input,out);
    return rh_sha3_native(input,out);
}
int main(void){
#ifndef RINHASH_HAVE_AVX512
    return 77;
#else
    if(!(rinhash_cpu_features()&RINHASH_CPU_FEATURE_AVX512F))return 77;
    uint32_t s=UINT32_C(0x72696e31);
    for(unsigned n=0;n<512;n++){
        uint8_t input[256],expected[256],actual[256],scalar[32];
        for(unsigned i=0;i<256;i++){s^=s<<13;s^=s>>17;s^=s<<5;input[i]=n==0?(i<32?0:i<64?255:(uint8_t)i):(uint8_t)s;}
        for(unsigned j=0;j<8;j++){
            CHECK(baseline(input+32*j,expected+32*j));
            CHECK(rh_sha3_native(input+32*j,scalar));
            CHECK(memcmp(scalar,expected+32*j,32)==0);
        }
        for(size_t k=1;k<=8;k++){
            memset(actual,0xa5,sizeof actual);
            CHECK(rh_sha3_avx512_group(input,k,actual));
            CHECK(memcmp(expected,actual,k*32)==0);
            for(size_t i=k*32;i<sizeof actual;i++)CHECK(actual[i]==0xa5);
            memcpy(actual,input,sizeof actual);
            CHECK(rh_sha3_avx512_group(actual,k,actual));
            CHECK(memcmp(expected,actual,k*32)==0);
            CHECK(memcmp(input+k*32,actual+k*32,sizeof actual-k*32)==0);
        }
    }
    uint8_t input[256]={0},out[256];
    CHECK(!rh_sha3_avx512_group(input,0,out));
    CHECK(!rh_sha3_avx512_group(input,9,out));
    CHECK(!rh_sha3_avx512_group(NULL,1,out));
    CHECK(!rh_sha3_avx512_group(input,1,NULL));
    puts("4096 AVX-512F SHA3 inputs plus all tails and in-place checks passed");
    return 0;
#endif
}
