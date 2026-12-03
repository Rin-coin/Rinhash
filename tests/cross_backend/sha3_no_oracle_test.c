#include "internal.h"
#include <string.h>
#include <stdio.h>
int main(void){
    if(rh_sha3_oracle_available())return 77;
    uint8_t input[32]={0},out[32],expected[32];
    memset(out,0xa5,32);
    if(rh_sha3_oracle(input,out))return 1;
    for(unsigned i=0;i<32;i++)if(out[i]!=0xa5)return 1;
    if(!rh_sha3_native(input,expected))return 1;
    if(!rh_sha3(input,out)||memcmp(expected,out,32))return 1;
    puts("Disabled OpenSSL oracle is unavailable; native stage remains functional");
    return 0;
}
