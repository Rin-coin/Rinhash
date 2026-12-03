# AVX2 backend
Eight independent fixed-header BLAKE3 computations using AVX2 lanes. Handles tails of one to seven records without reading beyond the input. Argon2d and SHA3 are shared dependency stages. GNU/Clang x86 builds only for now. AUTO prefers this backend when compiled and CPU/OS support is present. Performance and vector execution are pending.
