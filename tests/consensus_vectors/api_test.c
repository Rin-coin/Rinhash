#include "rinhash.h"
#include <string.h>
#define CHECK(x) do { if (!(x)) return __LINE__; } while(0)
int main(void) {
    uint8_t input[80]={0}, a[32], b[32], unchanged[32];
    int matched=-1;
    memset(a,0xa5,32); memcpy(unchanged,a,32);
    CHECK(rinhash_compute(input,79,a)==RINHASH_INVALID_ARGUMENT);
    CHECK(memcmp(a,unchanged,32)==0);
    CHECK(rinhash_compute(NULL,80,a)==RINHASH_INVALID_ARGUMENT);
    CHECK(rinhash_compute(input,80,NULL)==RINHASH_INVALID_ARGUMENT);
    CHECK(rinhash_compute(input,80,a)==RINHASH_OK);
    CHECK(rinhash_compute(input,80,b)==RINHASH_OK);
    CHECK(memcmp(a,b,32)==0);
    CHECK(rinhash_verify(input,80,a,&matched)==RINHASH_OK && matched==1);
    b[0]^=1;
    CHECK(rinhash_verify(input,80,b,&matched)==RINHASH_OK && matched==0);
    input[79]=1;
    CHECK(rinhash_compute(input,80,b)==RINHASH_OK && memcmp(a,b,32)!=0);
    return 0;
}
