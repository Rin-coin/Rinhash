#include "internal.h"
#include <stdio.h>
#include <string.h>
int main(void){
    if(!rh_blake3_oracle_available()){puts("Independent upstream BLAKE3 oracle disabled");return 77;}
    uint32_t s=UINT32_C(0x72696e31);
    for(unsigned n=0;n<4096;n++){
        uint8_t input[80],expected[32],actual[32],inplace[80];
        for(unsigned i=0;i<80;i++){
            s^=s<<13;s^=s>>17;s^=s<<5;
            input[i]=n==0?0:n==1?255:n==2?(uint8_t)i:n<643?(uint8_t)((n-3)/8==i?1u<<((n-3)%8):0):(uint8_t)s;
        }
        if(!rh_blake3_oracle(input,80,expected))return 1;
        if(!rh_blake3_native80(input,actual)||memcmp(expected,actual,32)){
            fprintf(stderr,"BLAKE3 mismatch %u\n",n);return 1;
        }
        memcpy(inplace,input,80);
        if(!rh_blake3_native80(inplace,inplace)||memcmp(inplace,expected,32)||memcmp(inplace+32,input+32,48))return 1;
        if(!rh_blake3(input,80,actual))return 1;
        if(memcmp(expected,actual,32))return 1;
    }
    uint8_t input[80]={0},out[32];
    if(rh_blake3_native80(NULL,out)||rh_blake3_native80(input,NULL))return 1;
    puts("4096 fixed-length BLAKE3 oracle comparisons passed");
    return 0;
}
