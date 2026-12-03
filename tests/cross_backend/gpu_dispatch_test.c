#include "backend.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d\n",__LINE__);return 1;}}while(0)
static unsigned calls;
static rinhash_status count2(uint32_t *n){*n=2;return RINHASH_OK;}
static rinhash_status zero(uint32_t *n){*n=0;return RINHASH_OK;}
static rinhash_status info(uint32_t i,rinhash_gpu_device_info *p){(void)i;(void)p;return RINHASH_OK;}
/* Synthetic test provider, never registered or exposed as a usable GPU. */
static rinhash_status success(uint32_t i,const uint8_t *in,size_t n,uint8_t *out){
    calls++;for(size_t j=0;j<n;j++)memset(out+j*32,in[j*80]^(uint8_t)i,32);return RINHASH_OK;
}
static rinhash_status fail(uint32_t i,const uint8_t *in,size_t n,uint8_t *out){
    (void)i;(void)in;calls++;memset(out,0,n*32);return RINHASH_DEVICE_ERROR;
}
int main(void){
    const rh_gpu_provider good={count2,info,success},bad={count2,info,fail},empty={zero,info,success};
    uint8_t input[160]={0},out[64],sentinel[64];
    input[0]=5;input[80]=9;memset(sentinel,0xa5,sizeof sentinel);memcpy(out,sentinel,64);
    CHECK(rh_gpu_execute(NULL,0,input,160,2,out,64)==RINHASH_UNSUPPORTED_BACKEND);
    CHECK(rh_gpu_execute(&empty,0,input,160,2,out,64)==RINHASH_UNSUPPORTED_BACKEND);
    CHECK(rh_gpu_execute(&good,2,input,160,2,out,64)==RINHASH_INVALID_ARGUMENT);
    CHECK(rh_gpu_execute(&good,0,input,159,2,out,64)==RINHASH_INVALID_ARGUMENT);
    CHECK(rh_gpu_execute(&good,0,input,160,2,out,63)==RINHASH_INVALID_ARGUMENT);
    CHECK(rh_gpu_execute(&good,0,NULL,160,2,out,64)==RINHASH_INVALID_ARGUMENT);
    CHECK(rh_gpu_execute(&good,0,input,160,2,input+1,64)==RINHASH_INVALID_ARGUMENT);
    CHECK(rh_gpu_execute(&good,0,input,160,SIZE_MAX,out,64)==RINHASH_INVALID_ARGUMENT);
    CHECK(rh_gpu_execute(&good,0,NULL,0,0,NULL,0)==RINHASH_OK);
    CHECK(calls==0&&memcmp(out,sentinel,64)==0);
    CHECK(rh_gpu_execute(&bad,1,input,160,2,out,64)==RINHASH_DEVICE_ERROR);
    CHECK(calls==1&&memcmp(out,sentinel,64)==0);
    CHECK(rh_gpu_execute(&good,1,input,160,2,out,64)==RINHASH_OK);
    CHECK(calls==2);
    for(size_t i=0;i<64;i++)CHECK(out[i]==(i<32?4:8));
    uint32_t n=99;
    CHECK(rinhash_gpu_device_count(RINHASH_BACKEND_CPU_SCALAR,&n)==RINHASH_INVALID_ARGUMENT&&n==99);
    CHECK(rinhash_gpu_device_count(RINHASH_BACKEND_CUDA,NULL)==RINHASH_INVALID_ARGUMENT);
    for(int b=RINHASH_BACKEND_CUDA;b<=RINHASH_BACKEND_METAL;b++){
        if(rh_gpu_provider_for_backend((rinhash_backend)b))continue;
        rinhash_gpu_device_info dev,copy;memset(&dev,0xa5,sizeof dev);memcpy(&copy,&dev,sizeof dev);
        CHECK(rinhash_gpu_device_count((rinhash_backend)b,&n)==RINHASH_UNSUPPORTED_BACKEND&&n==99);
        CHECK(rinhash_gpu_get_device_info((rinhash_backend)b,0,&dev)==RINHASH_UNSUPPORTED_BACKEND);
        CHECK(memcmp(&dev,&copy,sizeof dev)==0);
        CHECK(!rinhash_backend_available((rinhash_backend)b));
    }
    return 0;
}
