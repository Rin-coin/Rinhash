#include "internal.h"
#include <string.h>
#include <stdio.h>
#ifdef RINHASH_HAVE_NEON
static uint64_t next(uint64_t *s) {
    *s^=*s<<13;*s^=*s>>7;*s^=*s<<17;return *s;
}
#endif
int main(void) {
#ifndef RINHASH_HAVE_NEON
    return 77;
#else
    if(!(rinhash_cpu_features() & RINHASH_CPU_FEATURE_NEON))return 77;
    uint64_t state=UINT64_C(0x72696e6861736831);
    for(unsigned i=0;i<4096;i++) {
        uint64_t a[16],b[16];
        for(unsigned j=0;j<16;j++)a[j]=i==0?0:i==1?UINT64_MAX:next(&state);
        memcpy(b,a,sizeof a);rh_argon_permute_scalar(a);rh_argon_permute_neon(b);
        if(memcmp(a,b,sizeof a)){fprintf(stderr,"Permutation mismatch %u\n",i);return 1;}
    }
    rh_argon_workspace ws;rh_argon_workspace_begin(&ws);
    int status=0;
    for(unsigned i=0;i<771;i++) {
        uint8_t in[32],a[32],b[32],oracle[32];
        for(unsigned j=0;j<32;j++)in[j]=i==0?0:i==1?255:(uint8_t)next(&state);
        if(!rh_argon2d_native_with_permute(in,a,rh_argon_permute_scalar)||
           !rh_argon2d_native_with_permute(in,b,rh_argon_permute_neon)||
           memcmp(a,b,32)||(rh_argon2d_oracle_available()&&(!rh_argon2d_oracle(in,oracle)||memcmp(a,oracle,32)))) {
            fprintf(stderr,"Argon2d mismatch %u\n",i);status=1;break;
        }
    }
    rh_argon_workspace_end(&ws);
    if(!status)puts("4096 permutations and 771 Argon2d comparisons passed");
    return status;
#endif
}
