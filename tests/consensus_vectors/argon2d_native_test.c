#include "internal.h"
#include <stdio.h>
#include <string.h>
int main(void) {
    if(!rh_argon2d_oracle_available()){puts("Independent libargon2 oracle disabled");return 77;}
    uint8_t input[32],expected[32],actual[32];
    uint32_t state=UINT32_C(0x72696e31);
    for(unsigned n=0;n<771;n++) {
        for(unsigned i=0;i<32;i++) {
            state^=state<<13;state^=state>>17;state^=state<<5;
            input[i]=n==0?0:n==1?255:n==2?(uint8_t)i:(uint8_t)state;
        }
        if(!rh_argon2d_oracle(input,expected)||!rh_argon2d_native(input,actual)||memcmp(expected,actual,32)) {
            fprintf(stderr,"Argon2d mismatch at case %u\n",n);return 1;
        }
    }
    if(rh_argon2d_native(NULL,actual)||rh_argon2d_native(input,NULL)) return 1;
    puts("771 native Argon2d stage comparisons passed");return 0;
}
