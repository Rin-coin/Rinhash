#include "internal.h"
#include <openssl/evp.h>
int rh_sha3_oracle(const uint8_t input[32], uint8_t out[32]) {
    unsigned int len=0;
    return EVP_Digest(input, 32, out, &len, EVP_sha3_256(), NULL)==1 && len==32;
}

int rh_sha3(const uint8_t input[32],uint8_t out[32]){
#ifdef RINHASH_USE_NATIVE_SHA3
    return rh_sha3_native(input,out);
#else
    return rh_sha3_oracle(input,out);
#endif
}
