#include "internal.h"
#ifdef RINHASH_HAVE_UPSTREAM_BLAKE3
#include <blake3.h>
#endif
int rh_blake3_oracle_available(void){
#ifdef RINHASH_HAVE_UPSTREAM_BLAKE3
    return 1;
#else
    return 0;
#endif
}
int rh_blake3_oracle(const uint8_t *input,size_t len,uint8_t out[32]){
#ifdef RINHASH_HAVE_UPSTREAM_BLAKE3
    if((!input&&len)||!out)return 0;
    blake3_hasher h;
    blake3_hasher_init(&h);
    if(len)blake3_hasher_update(&h,input,len);
    blake3_hasher_finalize(&h,out,32);
    return 1;
#else
    (void)input;(void)len;(void)out;
    return 0;
#endif
}
int rh_blake3(const uint8_t *input,size_t len,uint8_t out[32]){
#ifdef RINHASH_USE_NATIVE_BLAKE3
    if(len==80)return rh_blake3_native80(input,out);
#endif
    return rh_blake3_oracle(input,len,out);
}
