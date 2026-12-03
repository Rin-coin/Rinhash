#include "internal.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"line %d\n",__LINE__); return 1; } } while(0)
static int baseline(const uint8_t input[32],uint8_t out[32]){
    if(rh_argon2d_oracle_available())return rh_argon2d_oracle(input,out);
    return rh_argon2d_native_with_permute(input,out,rh_argon_permute_scalar);
}
int main(void) {
    uint8_t input[32]={0}, expected[32], actual[32];
    rh_argon_workspace outer,inner;
    CHECK(baseline(input,expected));
    rh_argon_workspace_begin(&outer);
    CHECK(rh_argon2d(input,actual));
    CHECK(memcmp(expected,actual,32)==0);
    CHECK(outer.memory && outer.capacity>=65536 && !outer.leased);
    uint8_t *first=outer.memory;
    for(unsigned i=0;i<32;i++) {
        input[i]=(uint8_t)(i+1);
        rh_argon_workspace_begin(&inner);
        CHECK(baseline(input,expected));
        rh_argon_workspace_end(&inner);
        CHECK(rh_argon2d(input,actual));
        CHECK(memcmp(expected,actual,32)==0);
        CHECK(outer.memory==first && !outer.leased);
        CHECK(rh_argon2d_native(input,actual));
        CHECK(memcmp(expected,actual,32)==0);
        CHECK(outer.memory==first && !outer.leased);
        for(size_t j=0;j<65536;j++) CHECK(outer.memory[j]==0);
    }
    rh_argon_workspace_end(&outer);
    CHECK(!outer.memory && !outer.capacity);
    CHECK(rh_argon2d(input,actual));
    CHECK(memcmp(expected,actual,32)==0);
    return 0;
}
