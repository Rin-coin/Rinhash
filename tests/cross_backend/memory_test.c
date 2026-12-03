#include "internal.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"line %d\n",__LINE__);return 1;}}while(0)
int main(void){
    uint8_t buffer[130],a[32],b[32];
    memset(buffer,0xa5,sizeof buffer);
    rh_secure_zero(NULL,0);
    rh_secure_zero(buffer+1,0);
    CHECK(buffer[1]==0xa5);
    rh_secure_zero(buffer+1,128);
    CHECK(buffer[0]==0xa5&&buffer[129]==0xa5);
    for(size_t i=1;i<129;i++)CHECK(buffer[i]==0);
    for(unsigned i=0;i<32;i++)a[i]=(uint8_t)(i*17);
    memcpy(b,a,32);CHECK(rh_digest_equal32(a,b));
    CHECK(rh_digest_equal32(a,a));
    for(unsigned i=0;i<256;i++){
        b[i/8]^=(uint8_t)(1u<<(i%8));
        CHECK(!rh_digest_equal32(a,b));
        CHECK(!rh_digest_equal32(b,a));
        b[i/8]^=(uint8_t)(1u<<(i%8));
        CHECK(rh_digest_equal32(a,b));
    }
    rh_argon_workspace ws;rh_argon_workspace_begin(&ws);
    uint8_t *p=rh_argon_scratch_acquire(64);CHECK(p);
    memset(p,0xa5,64);rh_argon_scratch_release(p,64);
    CHECK(!ws.leased);
    for(size_t i=0;i<64;i++)CHECK(p[i]==0);
    p=rh_argon_scratch_acquire(128);CHECK(p&&ws.capacity>=128);
    memset(p,0xa5,128);rh_argon_scratch_release(p,128);
    for(size_t i=0;i<128;i++)CHECK(p[i]==0);
    rh_argon_workspace_end(&ws);
    CHECK(!ws.memory&&!ws.capacity&&!ws.leased&&!ws.previous);
    return 0;
}
