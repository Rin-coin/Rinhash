#include "internal.h"
#include <stdio.h>
#include <string.h>
int main(void){
    if(!rh_sha3_oracle_available()){puts("Independent OpenSSL oracle disabled");return 77;}
    uint8_t input[32],expected[32],actual[32];
    uint32_t s=UINT32_C(0x72696e31);
    for(unsigned n=0;n<4096;n++){
        for(unsigned i=0;i<32;i++){
            s^=s<<13;s^=s>>17;s^=s<<5;
            input[i]=n==0?0:n==1?255:n==2?(uint8_t)i:(uint8_t)s;
        }
        if(!rh_sha3_oracle(input,expected)||!rh_sha3_native(input,actual)||memcmp(expected,actual,32)){
            fprintf(stderr,"SHA3 mismatch %u\n",n);return 1;
        }
        memcpy(actual,input,32);
        if(!rh_sha3_native(actual,actual)||memcmp(expected,actual,32))return 1;
        if(!rh_sha3(input,actual)||memcmp(expected,actual,32))return 1;
    }
    if(rh_sha3_native(NULL,actual)||rh_sha3_native(input,NULL))return 1;
    puts("4096 SHA3-256 oracle comparisons passed");return 0;
}
