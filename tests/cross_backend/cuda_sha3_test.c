#include "internal.h"
#include "stage_api.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d\n",__LINE__);return 1;}}while(0)
#define N 4096
static uint8_t input[N*32],expected[N*32],actual[N*32+16];
int main(void){
    if(!rh_cuda_stage_test_available()){puts("No CUDA device available");return 77;}
    uint32_t s=UINT32_C(0x72696e31);
    for(unsigned n=0;n<N;n++){
        for(unsigned i=0;i<32;i++){
            s^=s<<13;s^=s>>17;s^=s<<5;
            input[n*32+i]=n==0?0:n==1?255:n==2?(uint8_t)i:n<259?(uint8_t)((n-3)/8==i?1u<<((n-3)%8):0):(uint8_t)s;
        }
        CHECK(rh_sha3_native(input+n*32,expected+n*32));
        if(rh_sha3_oracle_available()){
            uint8_t oracle[32];CHECK(rh_sha3_oracle(input+n*32,oracle));
            CHECK(memcmp(oracle,expected+n*32,32)==0);
        }
    }
    const size_t sizes[]={1,31,32,33,127,128,129,257,N};
    for(size_t j=0;j<sizeof sizes/sizeof sizes[0];j++){
        size_t n=sizes[j];memset(actual,0xa5,sizeof actual);
        CHECK(rh_cuda_sha3_test_batch(input,n,actual)==RINHASH_OK);
        CHECK(memcmp(actual,expected,n*32)==0);
        for(size_t i=n*32;i<sizeof actual;i++)CHECK(actual[i]==0xa5);
    }
    memcpy(actual,input,sizeof input);
    CHECK(rh_cuda_sha3_test_batch(actual,N,actual)==RINHASH_OK);
    CHECK(memcmp(actual,expected,sizeof expected)==0);
    CHECK(rh_cuda_sha3_test_batch(NULL,0,NULL)==RINHASH_OK);
    CHECK(rh_cuda_sha3_test_batch(NULL,1,actual)==RINHASH_INVALID_ARGUMENT);
    CHECK(rh_cuda_sha3_test_batch(input,1,NULL)==RINHASH_INVALID_ARGUMENT);
    CHECK(rh_cuda_sha3_test_batch(input,65537,actual)==RINHASH_INVALID_ARGUMENT);
    puts("4096 CUDA SHA3 inputs, launch tails and in-place operation matched CPU");
    return 0;
}
