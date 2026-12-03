#include "internal.h"
#include "stage_api.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d\n",__LINE__);return 1;}}while(0)
#define N 771
static uint8_t input[N*32],expected[N*32],actual[N*32+16];
int main(void){
    if(!rh_cuda_stage_test_available()){puts("No CUDA device available");return 77;}
    uint32_t s=UINT32_C(0x72696e31);
    for(unsigned n=0;n<N;n++){
        for(unsigned i=0;i<32;i++){
            s^=s<<13;s^=s>>17;s^=s<<5;
            input[n*32+i]=n==0?0:n==1?255:n==2?(uint8_t)i:(uint8_t)s;
        }
        CHECK(rh_argon2d_native(input+n*32,expected+n*32));
        if(rh_argon2d_oracle_available()){
            uint8_t oracle[32];CHECK(rh_argon2d_oracle(input+n*32,oracle));
            CHECK(memcmp(oracle,expected+n*32,32)==0);
        }
    }
    const size_t sizes[]={1,31,32,33,255,256,257,771};
    const unsigned widths[]={1,4,8,16,32};
    for(size_t w=0;w<sizeof widths/sizeof widths[0];w++){
    for(size_t j=0;j<sizeof sizes/sizeof sizes[0];j++){
        size_t n=sizes[j];memset(actual,0xa5,sizeof actual);
        CHECK(rh_cuda_argon2d_test_batch_width(input,n,actual,widths[w])==RINHASH_OK);
        CHECK(memcmp(actual,expected,n*32)==0);
        for(size_t i=n*32;i<sizeof actual;i++)CHECK(actual[i]==0xa5);
    }
    printf("Argon2d width %u: 771 inputs and tails matched CPU\n",widths[w]);
    }
    for(size_t j=0;j<sizeof sizes/sizeof sizes[0];j++){
        size_t n=sizes[j];memset(actual,0xa5,sizeof actual);
        CHECK(rh_cuda_argon2d_test_batch_shuffle16(input,n,actual)==RINHASH_OK);
        CHECK(memcmp(actual,expected,n*32)==0);
        for(size_t i=n*32;i<sizeof actual;i++)CHECK(actual[i]==0xa5);
    }
    CHECK(rh_cuda_argon2d_test_batch_shuffle16(NULL,0,NULL)==RINHASH_OK);
    CHECK(rh_cuda_argon2d_test_batch_shuffle16(NULL,1,actual)==RINHASH_INVALID_ARGUMENT);
    puts("Argon2d shuffle16: 771 inputs and tails matched CPU");
    rinhash_status (*variants[])(const uint8_t*,size_t,uint8_t*)={
        rh_cuda_argon2d_test_batch_shuffle16_v2,rh_cuda_argon2d_test_batch_swizzle16,
        rh_cuda_argon2d_test_batch_direct16,rh_cuda_argon2d_test_batch_swizzle_direct16
    };
    const char *labels[]={"shuffle16_v2","swizzle16","direct16","swizzle_direct16"};
    for(size_t v=0;v<sizeof variants/sizeof variants[0];v++){
        for(size_t j=0;j<sizeof sizes/sizeof sizes[0];j++){
            size_t n=sizes[j];memset(actual,0xa5,sizeof actual);
            CHECK(variants[v](input,n,actual)==RINHASH_OK);
            CHECK(memcmp(actual,expected,n*32)==0);
            for(size_t i=n*32;i<sizeof actual;i++)CHECK(actual[i]==0xa5);
        }
        CHECK(variants[v](NULL,0,NULL)==RINHASH_OK);
        CHECK(variants[v](NULL,1,actual)==RINHASH_INVALID_ARGUMENT);
        CHECK(variants[v](input,4097,actual)==RINHASH_INVALID_ARGUMENT);
        printf("Argon2d %s: 771 inputs and tails matched CPU\n",labels[v]);
    }
    CHECK(rh_cuda_argon2d_test_batch_width(input,1,actual,3)==RINHASH_INVALID_ARGUMENT);
    CHECK(rh_cuda_argon2d_test_batch(NULL,0,NULL)==RINHASH_OK);
    CHECK(rh_cuda_argon2d_test_batch(NULL,1,actual)==RINHASH_INVALID_ARGUMENT);
    CHECK(rh_cuda_argon2d_test_batch(input,4097,actual)==RINHASH_INVALID_ARGUMENT);
    puts("771 CUDA Argon2d inputs, launch tails and tile tails matched CPU");
    return 0;
}
