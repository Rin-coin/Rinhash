# Native Argon2d foundation

The new internal primitives implement unkeyed BLAKE2b (RFC 7693) and H-prime (RFC 9106 section 3.3), with explicit little-endian encoding and variable digest sizes. They are not yet used by the production hash path. The existing libargon2 reference and workspace callbacks are unchanged.

Next: fixed v1 parameter initialization H0, 1024-byte initial blocks, BlaMka permutation, Argon2d reference indexing, second-pass XOR, finalization, and independent comparison against libargon2 before enabling native execution. No speedup or dependency removal is claimed yet.

BLAKE2b tests include published empty and abc digests; H-prime tests exercise boundary output sizes and composition. Independent H-prime known-answer vectors and full execution remain pending.

## Fixed-parameter native implementation

native.c implements H0, two initial 1024-byte blocks, BlaMka row/column permutation, single-lane data-dependent reference indexing, two passes with version 0x13 XOR semantics, and final H-prime. A differential test compares 771 deterministic 32-byte inputs with the existing libargon2 stage, and a second test (tests/consensus_vectors/argon2d_e2e_test.c) substitutes the native stage into the full pipeline and verifies the 771 committed end-to-end vectors. Both were executed and passed on Linux x86_64 on 2026-12-03 (see docs/roadmap.md Progress log), as did an ASan/UBSan run. The native routine is experimental and not dispatched by the public API. It allocates 64 KiB per call; its scratch and stack seed/parameter buffers are now wiped with OPENSSL_cleanse before freeing/returning, but workspace reuse is still pending — the native routine does not yet allocate through the per-worker rh_argon_workspace, and that integration is the remaining step before enabling native dispatch. It handles public PoW inputs only, not general password hashing. No performance claim is made.

## Opt-in dispatch and shared scratch

Configure with -DRINHASH_USE_NATIVE_ARGON2D=ON to route the public CPU hash pipeline through native Argon2d. Default remains libargon2 until the new configuration is validated. Native scratch uses the existing per-worker thread-local scope, or malloc outside a scope, and is cleansed before release in either case. The direct libargon2 oracle is retained for differential tests even in native-enabled builds, avoiding self-comparison. Workspace tests check reuse and zeroization. Run the complete CTest suite in both configurations; this change has not itself been executed or benchmarked.

## SSE2 BlaMka permutation

The SSE2 kernel computes two independent 64-bit G operations at once using unsigned low-32-bit products, modular additions and rotates. Native Argon2d chooses its permutation once per hash. Configure both RINHASH_USE_NATIVE_ARGON2D=ON and RINHASH_USE_ARGON2D_SSE2=ON to enable it in public CPU hashing. If SSE2 is unavailable, native scalar permutation is used. This internal stage selection is independent of the requested BLAKE3 batch backend; it does not change the existing public backend IDs. Both flags default OFF pending validation. The test compares 4096 permutations and 771 complete Argon2d stages against native scalar and libargon2. Tests and performance measurements are pending for this change.
