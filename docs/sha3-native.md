# Native SHA3-256

The fixed-length 32-byte input implementation follows FIPS 202: rate 136 bytes, capacity 64 bytes, SHA3 domain suffix 0x06, final pad bit 0x80 at byte 135, and one Keccak-f[1600] permutation of 24 rounds. Lane encoding is explicitly little endian. This is SHA3-256, not legacy Keccak-256.

Enable with -DRINHASH_USE_NATIVE_SHA3=ON. OpenSSL remains the default and independent oracle; it is still required for other library operations. The new test compares 4096 deterministic inputs, in-place input/output, and the selected stage against OpenSSL. Run the complete legacy vector suite with native SHA3 enabled, alone and with native Argon2d enabled. New tests and throughput measurements have not been executed by this change. SIMD implementations will reuse the same state convention.
