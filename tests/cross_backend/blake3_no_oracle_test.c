#include "internal.h"
#include <string.h>
#include <stdio.h>
int main(void){
    if(rh_blake3_oracle_available())return 77;
    uint8_t input[80]={0},out[32],expected[32];
    memset(out,0xa5,32);
    if(rh_blake3_oracle(input,80,out)||rh_blake3(input,79,out))return 1;
    for(unsigned i=0;i<32;i++)if(out[i]!=0xa5)return 1;
    if(!rh_blake3_native80(input,expected))return 1;
    if(!rh_blake3(input,80,out)||memcmp(expected,out,32))return 1;
    puts("Disabled upstream oracle is unavailable; native fixed-length stage works");
    return 0;
}
