#include "internal.h"
#include <blake3.h>
void rh_blake3(const uint8_t *input, size_t len, uint8_t out[32]) {
    blake3_hasher h;
    blake3_hasher_init(&h);
    blake3_hasher_update(&h, input, len);
    blake3_hasher_finalize(&h, out, 32);
}
