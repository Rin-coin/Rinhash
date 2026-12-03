# Native fixed-length BLAKE3

The unkeyed scalar kernel processes exactly 80 bytes as a single chunk: a 64-byte CHUNK_START block followed by a zero-padded 16-byte CHUNK_END | ROOT block. Both compression counters are zero, each compression has seven rounds, and the first eight little-endian output words form the 32-byte digest. This is not a general-purpose streaming or keyed BLAKE3 implementation.

RINHASH_USE_NATIVE_BLAKE3=ON selects the local kernel for fixed-length scalar calls. Other lengths retain the upstream implementation. The existing SIMD backends are unchanged. The upstream library remains required for the oracle and other lengths. A differential test covers 4096 inputs including all 640 single-bit positions, exact in-place operation and the selected stage. A separate end-to-end test explicitly calls all three native scalar stages against the 771 legacy vectors regardless of build dispatch options. Execution and performance validation remain pending.

## Optional upstream provider
RINHASH_ENABLE_UPSTREAM_BLAKE3=OFF requires RINHASH_USE_NATIVE_BLAKE3=ON. The internal stage returns failure for unsupported lengths without modifying output; the public fixed-80-byte API is unchanged. Independent oracle comparisons skip when the upstream provider is disabled. Full legacy vectors remain enabled. No upstream download occurs in standalone builds.
