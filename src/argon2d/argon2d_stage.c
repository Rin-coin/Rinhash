#include "internal.h"
#include <argon2.h>
int rh_argon2d(const uint8_t input[32], uint8_t out[32]) {
    static const uint8_t salt[] = "RinCoinSalt";
    return argon2_hash(2, 64, 1, input, 32, salt, sizeof salt-1, out, 32,
        NULL, 0, Argon2_d, ARGON2_VERSION_13) == ARGON2_OK;
}
