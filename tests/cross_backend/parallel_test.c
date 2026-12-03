#include "rinhash.h"
#include <string.h>
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d\n",__LINE__);return 1; } } while(0)
int main(void) {
    enum { N=37 };
    uint8_t input[N*80], expected[N*32], output[N*32], sentinel[N*32];
    for(size_t i=0;i<sizeof input;i++) input[i]=(uint8_t)(i*31u+i/80u);
    CHECK(rinhash_compute_batch(RINHASH_BACKEND_CPU_SCALAR,input,sizeof input,N,expected,sizeof expected)==RINHASH_OK);
    memset(sentinel,0xa5,sizeof sentinel);
    memcpy(output,sentinel,sizeof output);
    CHECK(rinhash_compute_batch_parallel(RINHASH_BACKEND_AUTO,input,sizeof input,N,output,sizeof output,0)==RINHASH_INVALID_ARGUMENT);
    CHECK(rinhash_compute_batch_parallel(RINHASH_BACKEND_AUTO,input,sizeof input,N,output,sizeof output,257)==RINHASH_INVALID_ARGUMENT);
    CHECK(memcmp(output,sentinel,sizeof output)==0);
    const unsigned workers[]={1,2,3,8,64,256};
    for(size_t i=0;i<sizeof workers/sizeof workers[0];i++) {
        memcpy(output,sentinel,sizeof output);
        rinhash_status status=rinhash_compute_batch_parallel(RINHASH_BACKEND_CPU_SCALAR,input,sizeof input,N,output,sizeof output,workers[i]);
        if(workers[i]>1 && !rinhash_cpu_parallel_available()) {
            CHECK(status==RINHASH_UNSUPPORTED_BACKEND);
            CHECK(memcmp(output,sentinel,sizeof output)==0);
        } else {
            CHECK(status==RINHASH_OK);
            CHECK(memcmp(output,expected,sizeof output)==0);
        }
    }
    return 0;
}
