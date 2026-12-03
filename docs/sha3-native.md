# Native SHA3-256

The fixed-length 32-byte input implementation follows FIPS 202: rate 136 bytes, capacity 64 bytes, SHA3 domain suffix 0x06, final pad bit 0x80 at byte 135, and one Keccak-f[1600] permutation of 24 rounds. Lane encoding is explicitly little endian. This is SHA3-256, not legacy Keccak-256.

Enable with -DRINHASH_USE_NATIVE_SHA3=ON. OpenSSL remains the default and independent oracle; it is still required for other library operations. The new test compares 4096 deterministic inputs, in-place input/output, and the selected stage against OpenSSL. Run the complete legacy vector suite with native SHA3 enabled, alone and with native Argon2d enabled. New tests and throughput measurements have not been executed by this change. SIMD implementations will reuse the same state convention.

## SSE2 two-state SHA3
Two independent 32-byte inputs are mapped to the 64-bit lanes of each 128-bit vector. All 24 Keccak rounds operate lane-wise. Partial groups zero inactive lanes and only write active results. Enable both RINHASH_USE_NATIVE_SHA3 and RINHASH_USE_SHA3_SSE2 to use two-record groups in the public SSE2 batch backend; other backends are unchanged. The single-hash reference remains scalar or OpenSSL as configured. BLAKE3 and Argon2d are still computed separately per record in this SSE2 path. Differential tests cover 4096 inputs plus one-record tails, in-place operation and invalid arguments. New execution and performance measurement are pending.

## AVX2 four-state SHA3
The 256-bit vectors hold four independent 64-bit Keccak lanes. Enable both RINHASH_USE_NATIVE_SHA3 and RINHASH_USE_SHA3_AVX2 to use the native four-state kernel in AVX2 batches. Each existing eight-record BLAKE3 group feeds up to two SHA3 groups after the per-record Argon2d stage. All tail sizes 1 through 4 are supported; inactive lanes are zeroed and never stored. Without opt-in, the configured scalar SHA3 stage is retained. Differential tests cover 4096 inputs, all tail lengths, in-place calculation and output sentinels. The AVX2 compiler and CPU/OS restrictions are unchanged. New execution and throughput measurements are pending.

## AVX-512F eight-state SHA3
Eight independent fixed-length SHA3 states are mapped into 64-bit lanes of 512-bit vectors. The rho step uses AVX-512F variable 64-bit rotations; no AVX-512BW, DQ or VL instructions are required by the source. Enable RINHASH_USE_NATIVE_SHA3 and RINHASH_USE_SHA3_AVX512 to use up to two eight-record SHA3 groups for each sixteen-record BLAKE3 batch after per-record Argon2d. All tail lengths 1 through 8, in-place operation and output sentinels are covered by the new 4096-input oracle test. Runtime gating and compiler restrictions follow the existing AVX-512F backend. Tests and throughput measurements remain pending.
