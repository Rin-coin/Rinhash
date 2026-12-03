#include "internal.h"
#include "stage_api.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d\n",__LINE__);return 1;}}while(0)
#define N 129
static uint8_t input[N*1024],expected[N*1024],actual[N*1024+16];
static int run(size_t len,size_t n,int hp){
    uint32_t s=UINT32_C(0x72696e31);
    for(size_t i=0;i<N*len;i++){s^=s<<13;s^=s>>17;s^=s<<5;input[i]=(uint8_t)s;}
    for(size_t i=0;i<N;i++){
        const uint8_t *p=len?input+i*len:NULL;
        CHECK((hp?rh_argon_hprime(p,len,expected+i*n,n):rh_blake2b(p,len,expected+i*n,n)));
    }
    memset(actual,0xa5,sizeof actual);
    CHECK(rh_cuda_blake2b_test_batch(len?input:NULL,N,len,n,hp,actual)==RINHASH_OK);
    CHECK(memcmp(actual,expected,N*n)==0);
    for(size_t i=N*n;i<sizeof actual;i++)CHECK(actual[i]==0xa5);
    return 0;
}
int main(void){
    if(!rh_cuda_stage_test_available()){puts("No CUDA device available");return 77;}
    const size_t lengths[]={0,1,3,72,83,124,127,128,129,256,1024};
    const size_t b2[]={1,32,64},hp[]={1,32,64,65,96,97,1024};
    for(size_t i=0;i<sizeof lengths/sizeof lengths[0];i++){
        for(size_t j=0;j<sizeof b2/sizeof b2[0];j++)CHECK(!run(lengths[i],b2[j],0));
        for(size_t j=0;j<sizeof hp/sizeof hp[0];j++)CHECK(!run(lengths[i],hp[j],1));
    }
    CHECK(rh_cuda_blake2b_test_batch(NULL,0,0,32,1,NULL)==RINHASH_OK);
    CHECK(rh_cuda_blake2b_test_batch(input,1,1,65,0,actual)==RINHASH_INVALID_ARGUMENT);
    CHECK(rh_cuda_blake2b_test_batch(input,1,1,1025,1,actual)==RINHASH_INVALID_ARGUMENT);
    CHECK(rh_cuda_blake2b_test_batch(NULL,1,1,32,0,actual)==RINHASH_INVALID_ARGUMENT);
    puts("CUDA BLAKE2b/H-prime: 14190 CPU comparisons and launch tails matched");
    return 0;
}
