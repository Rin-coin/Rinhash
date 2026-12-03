#include "rinhash.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"line %d\n",__LINE__);return 1;}}while(0)
#define N 513
static uint8_t in[N*80],expected[N*32],out[N*32+16];
int main(void){
    rinhash_gpu_session *p=NULL;
    CHECK(rinhash_gpu_session_destroy(NULL)==RINHASH_OK);
    CHECK(rinhash_gpu_session_create(RINHASH_BACKEND_CPU_SCALAR,0,N,0,&p)==RINHASH_INVALID_ARGUMENT);
    CHECK(rinhash_gpu_session_create(RINHASH_BACKEND_CUDA,0,0,0,&p)==RINHASH_INVALID_ARGUMENT);
    CHECK(rinhash_gpu_session_create(RINHASH_BACKEND_CUDA,0,N,65537,&p)==RINHASH_INVALID_ARGUMENT);
    CHECK(rinhash_gpu_session_compute(NULL,NULL,0,0,NULL,0)==RINHASH_INVALID_ARGUMENT);
    CHECK(p==NULL);
    uint32_t n=0;
    rinhash_status s=rinhash_gpu_device_count(RINHASH_BACKEND_CUDA,&n);
    if(s==RINHASH_UNSUPPORTED_BACKEND||(s==RINHASH_OK&&!n)){
        CHECK(rinhash_gpu_session_create(RINHASH_BACKEND_CUDA,0,N,256,&p)==RINHASH_UNSUPPORTED_BACKEND);
        CHECK(p==NULL);puts("CUDA unavailable: session rejection verified");return 0;
    }
    CHECK(s==RINHASH_OK);
    CHECK(rinhash_gpu_session_create(RINHASH_BACKEND_CUDA,n,N,256,&p)==RINHASH_INVALID_ARGUMENT);
    for(uint32_t d=0;d<n;d++){
        CHECK(rinhash_gpu_session_create(RINHASH_BACKEND_CUDA,d,N,256,&p)==RINHASH_OK);
        CHECK(rinhash_gpu_session_compute(p,NULL,0,0,NULL,0)==RINHASH_OK);
        for(unsigned round=0;round<3;round++){
            for(size_t i=0;i<sizeof in;i++)in[i]=(uint8_t)(i*31u+i/80u+round*17u);
            CHECK(rinhash_compute_batch(RINHASH_BACKEND_CPU_SCALAR,in,sizeof in,N,expected,sizeof expected)==RINHASH_OK);
            const size_t sizes[]={1,255,256,257,N};
            for(size_t j=0;j<sizeof sizes/sizeof sizes[0];j++){
                size_t k=sizes[j];memset(out,0xa5,sizeof out);
                CHECK(rinhash_gpu_session_compute(p,in,sizeof in,k,out,sizeof out)==RINHASH_OK);
                CHECK(memcmp(out,expected,k*32)==0);
                for(size_t i=k*32;i<sizeof out;i++)CHECK(out[i]==0xa5);
            }
        }
        memset(out,0xa5,sizeof out);
        CHECK(rinhash_gpu_session_compute(p,in,sizeof in,N+1,out,sizeof out)==RINHASH_INVALID_ARGUMENT);
        CHECK(rinhash_gpu_session_compute(p,in,79,1,out,sizeof out)==RINHASH_INVALID_ARGUMENT);
        CHECK(rinhash_gpu_session_compute(p,in,sizeof in,1,in+1,32)==RINHASH_INVALID_ARGUMENT);
        for(size_t i=0;i<sizeof out;i++)CHECK(out[i]==0xa5);
        CHECK(rinhash_gpu_session_compute(p,in,sizeof in,1,out,sizeof out)==RINHASH_OK);
        CHECK(memcmp(out,expected,32)==0);
        CHECK(rinhash_gpu_session_destroy(p)==RINHASH_OK);p=NULL;
    }
    puts("CUDA reusable session, changed inputs, tile tails and validation passed");return 0;
}
