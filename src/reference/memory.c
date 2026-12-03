/* Internal memory helpers; no external crypto provider required. */
#include "internal.h"

/* Volatile unsigned-char stores are observable accesses under C11.
 * This wipes the specified object, not compiler spills or register copies. */
void rh_secure_zero(void *memory,size_t size) {
    volatile unsigned char *p=(volatile unsigned char *)memory;
    for(size_t i=0;i<size;i++)p[i]=0;
}

/* Fixed-work comparison: read every byte, irrespective of mismatch position.
 * Volatile accesses prevent replacement by an early-exit memcmp.
 * Machine-code timing still requires target/compiler-specific review. */
int rh_digest_equal32(const uint8_t a[32],const uint8_t b[32]) {
    const volatile unsigned char *x=a,*y=b;
    unsigned diff=0;
    for(size_t i=0;i<32;i++)diff|=(unsigned)x[i]^(unsigned)y[i];
    return diff==0;
}
