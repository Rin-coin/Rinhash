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

## AVX2 BlaMka permutation

The AVX2 implementation computes the four G operations in each half-round using four 64-bit lanes. Register permutations implement the diagonal round without gathering scalar elements. It uses AVX2 unsigned 32x32 multiplication and modular 64-bit arithmetic. Enable RINHASH_USE_NATIVE_ARGON2D and RINHASH_USE_ARGON2D_AVX2 to opt in; AVX2 takes precedence over SSE2 when both are enabled and available. Unsupported configurations fall back to the enabled SSE2 or scalar path. Compiler restrictions follow the existing AVX2 backend. The new differential test covers 4096 permutations and 771 complete hashes against scalar and the independent libargon2 oracle. SSE2 equivalence is covered transitively by its separate test. Execution and performance validation remain pending.

## AVX-512F paired permutations

Two independent row permutations, then two independent column permutations, are packed into eight 64-bit lanes. Each half-round computes eight G operations; permutations stay within each four-lane group. Row/column dependencies and Argon2d reference indexing are unchanged. Enable RINHASH_USE_NATIVE_ARGON2D and RINHASH_USE_ARGON2D_AVX512 to opt in; available AVX-512F takes precedence over enabled AVX2 and SSE2, otherwise scalar. Only existing AVX-512F compiler configurations are used. The differential test covers 4096 pairs (8192 permutations) and 771 full stages against scalar and libargon2. Execution, instruction audit and performance measurement are pending.

## AArch64 NEON permutation

Two independent 64-bit G operations are packed into a 128-bit vector. Unsigned narrowing extracts the low 32 bits of each input word before widening multiplication; additions and rotations retain 64-bit modular semantics. The row/column schedule and scratch management are unchanged. Enable RINHASH_USE_NATIVE_ARGON2D=ON and RINHASH_USE_ARGON2D_NEON=ON to select it on supported AArch64 builds. The scalar path remains the fallback. ARM32 and MSVC ARM64 are not enabled. The differential suite checks 4096 permutations and 771 complete Argon2d stages against scalar and libargon2, skipping unsupported hosts. Execution and throughput measurements remain pending.
