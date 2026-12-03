# AVX-512F backend
Sixteen independent fixed-header BLAKE3 lanes with native 32-bit rotates. Partial groups are zero padded without reading inactive records. Argon2d and SHA3 remain per-record dependency calls. GNU/Clang x86 builds only. Requires AVX-512F and OS ZMM state support. Disable with RINHASH_ENABLE_AVX512=OFF. Vector execution, instruction audit and performance validation pending.
