#include "internal.h"
#include "stage_api.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d\n",__LINE__);return 1;}}while(0)
int main(void){
    if(!rh_cuda_stage_test_available()){puts("No CUDA device available");return 77;}
    static uint8_t input[4096*80],expected[4096*32],actual[4096*32];
    uint32_t s=UINT32_C(0x72696e31);
    for(unsigned n=0;n<4096;n++){
        for(unsigned i=0;i<80;i++){
            s^=s<<13;s^=s>>17;s^=s<<5;
            input[n*80+i]=n==0?0:n==1?255:n==2?(uint8_t)i:n<643?(uint8_t)((n-3)/8==i?1u<<((n-3)%8):0):(uint8_t)s;
        }
        CHECK(rh_blake3_native80(input+n*80,expected+n*32));
        if(rh_blake3_oracle_available()){
            uint8_t oracle[32];CHECK(rh_blake3_oracle(input+n*80,80,oracle));
            CHECK(memcmp(oracle,expected+n*32,32)==0);
        }
    }
    const size_t sizes[]={1,127,128,129,257,4096};
    for(size_t j=0;j<sizeof sizes/sizeof sizes[0];j++){
        size_t n=sizes[j];memset(actual,0xa5,sizeof actual);
        CHECK(rh_cuda_blake3_test_batch(input,n,actual)==RINHASH_OK);
        CHECK(memcmp(actual,expected,n*32)==0);
        for(size_t i=n*32;i<sizeof actual;i++)CHECK(actual[i]==0xa5);
    }
    CHECK(rh_cuda_blake3_test_batch(NULL,0,NULL)==RINHASH_OK);
    CHECK(rh_cuda_blake3_test_batch(NULL,1,actual)==RINHASH_INVALID_ARGUMENT);
    CHECK(rh_cuda_blake3_test_batch(input,65537,actual)==RINHASH_INVALID_ARGUMENT);
    puts("4096 CUDA BLAKE3 inputs and launch tails matched CPU");
    return 0;
}
