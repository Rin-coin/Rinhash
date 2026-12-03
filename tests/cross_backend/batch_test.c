#include "rinhash.h"
#include <stdint.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) return __LINE__; } while (0)
int main(void) {
    uint8_t input[240]={0}, output[96], expected[96], sentinel[96];
    input[80]=1; input[239]=255;
    for(size_t i=0;i<3;i++)
        CHECK(rinhash_compute(input+i*80,80,expected+i*32)==RINHASH_OK);
    CHECK(rinhash_backend_available(RINHASH_BACKEND_AUTO));
    CHECK(rinhash_backend_available(RINHASH_BACKEND_CPU_SCALAR));
    CHECK(!rinhash_backend_available(RINHASH_BACKEND_CUDA));
    CHECK(rinhash_compute_batch(RINHASH_BACKEND_AUTO,input,240,3,output,96)==RINHASH_OK);
    CHECK(memcmp(output,expected,96)==0);
    CHECK(rinhash_compute_batch(RINHASH_BACKEND_CPU_SCALAR,input,240,3,output,96)==RINHASH_OK);
    CHECK(memcmp(output,expected,96)==0);
    memset(output,0xa5,96);memcpy(sentinel,output,96);
    CHECK(rinhash_compute_batch(RINHASH_BACKEND_CUDA,input,240,3,output,96)==RINHASH_UNSUPPORTED_BACKEND);
    CHECK(rinhash_compute_batch(RINHASH_BACKEND_AUTO,input,239,3,output,96)==RINHASH_INVALID_ARGUMENT);
    CHECK(rinhash_compute_batch(RINHASH_BACKEND_AUTO,input,240,3,output,95)==RINHASH_INVALID_ARGUMENT);
    CHECK(rinhash_compute_batch(RINHASH_BACKEND_AUTO,input,240,SIZE_MAX,output,96)==RINHASH_INVALID_ARGUMENT);
    CHECK(rinhash_compute_batch((rinhash_backend)99,input,240,3,output,96)==RINHASH_INVALID_ARGUMENT);
    CHECK(rinhash_compute_batch(RINHASH_BACKEND_AUTO,NULL,240,3,output,96)==RINHASH_INVALID_ARGUMENT);
    CHECK(rinhash_compute_batch(RINHASH_BACKEND_AUTO,input,240,3,NULL,96)==RINHASH_INVALID_ARGUMENT);
    CHECK(memcmp(output,sentinel,96)==0);
    CHECK(rinhash_compute_batch(RINHASH_BACKEND_AUTO,input,240,3,input+1,96)==RINHASH_INVALID_ARGUMENT);
    CHECK(rinhash_compute_batch(RINHASH_BACKEND_AUTO,NULL,0,0,NULL,0)==RINHASH_OK);
    return 0;
}
