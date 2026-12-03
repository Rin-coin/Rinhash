#include "internal.h"
#include <string.h>
#include <stdio.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d\n",__LINE__);return 1;}}while(0)
static int baseline(const uint8_t input[32],uint8_t out[32]){
    if(rh_sha3_oracle_available())return rh_sha3_oracle(input,out);
    return rh_sha3_native(input,out);
}
int main(void){
#ifndef RINHASH_HAVE_NEON
    return 77;
#else
    if(!(rinhash_cpu_features()&RINHASH_CPU_FEATURE_NEON))return 77;
    uint32_t s=UINT32_C(0x72696e31);
    for(unsigned n=0;n<2048;n++){
        uint8_t input[64],expected[64],actual[64],scalar[32];
        for(unsigned i=0;i<64;i++){s^=s<<13;s^=s>>17;s^=s<<5;input[i]=n==0?(i<32?0:255):(uint8_t)s;}
        for(unsigned j=0;j<2;j++){
            CHECK(baseline(input+32*j,expected+32*j));
            CHECK(rh_sha3_native(input+32*j,scalar));
            CHECK(memcmp(scalar,expected+32*j,32)==0);
        }
        CHECK(rh_sha3_neon_group(input,2,actual));
        CHECK(memcmp(expected,actual,64)==0);
        memset(actual,0xa5,64);
        CHECK(rh_sha3_neon_group(input,1,actual));
        CHECK(memcmp(expected,actual,32)==0);
        for(unsigned i=32;i<64;i++)CHECK(actual[i]==0xa5);
        memcpy(actual,input,64);
        CHECK(rh_sha3_neon_group(actual,1,actual));
        CHECK(memcmp(expected,actual,32)==0);
        CHECK(memcmp(input+32,actual+32,32)==0);
        memcpy(actual,input,64);
        CHECK(rh_sha3_neon_group(actual,2,actual));
        CHECK(memcmp(expected,actual,64)==0);
    }
    uint8_t input[64]={0},out[64];
    CHECK(!rh_sha3_neon_group(input,0,out));
    CHECK(!rh_sha3_neon_group(input,3,out));
    CHECK(!rh_sha3_neon_group(NULL,1,out));
    CHECK(!rh_sha3_neon_group(input,1,NULL));
    puts("4096 paired SHA3 inputs plus tail and in-place checks passed");
    return 0;
#endif
}
