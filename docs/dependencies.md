# Dependencies
Initial CPU integration uses upstream BLAKE3 C (CC0-1.0 OR Apache-2.0), libargon2 (CC0-1.0 OR Apache-2.0) and OpenSSL 3 (Apache-2.0). Preserve applicable license notices when distributing. MIT does not replace dependency licenses. No legacy Go or CUDA source is copied into this implementation. Audit actual dependency versions and notices before release.

Native scalar BLAKE3 (fixed 80 bytes), fixed-parameter Argon2d and fixed-32-byte SHA3 now exist. All three are opt-in; external dependencies are still required at build time and remain independent oracles. The fully native scalar end-to-end test exercises all three local implementations directly against the legacy vectors. Dependency-free configuration and validation remain future work.

## Optional libargon2
Set RINHASH_ENABLE_LIBARGON2=OFF and RINHASH_USE_NATIVE_ARGON2D=ON together to omit libargon2 headers and linkage. Incompatible configurations are rejected during CMake configure. The default remains libargon2 enabled and native Argon2d off. Independent oracle-only tests explicitly skip without libargon2; workspace, permutation, dispatch and legacy consensus tests remain enabled, with native scalar as the comparison baseline where necessary. OpenSSL and upstream BLAKE3 are still required. Build and execution of the new configuration are pending.

## Internal memory helpers
The native Argon2d workspace and public digest verification no longer call OpenSSL_cleanse or CRYPTO_memcmp. Internal C11 helpers use volatile unsigned-char stores and fixed-length full-input comparison. Workspace growth allocates a replacement before wiping and freeing the old allocation; release wipes the full leased capacity. The helpers do not promise wiping compiler-generated register or stack copies, and constant-time machine-code behavior needs compiler/target review. OpenSSL is still required for the SHA3 oracle/default stage. New tests and performance measurements remain pending.

## Optional OpenSSL
Set RINHASH_ENABLE_OPENSSL=OFF and RINHASH_USE_NATIVE_SHA3=ON together to omit OpenSSL discovery, headers and linkage. Invalid combinations are rejected at configure time. The default remains OpenSSL enabled and native SHA3 off. Independent OpenSSL-only differential tests skip when disabled; SIMD and dispatch tests use native scalar as their baseline. Legacy consensus vectors remain independent checks. Upstream BLAKE3 is still mandatory; libargon2 is separately optional. New build configurations and tests remain unexecuted.

## Optional upstream BLAKE3 and standalone CPU configuration
Set RINHASH_ENABLE_UPSTREAM_BLAKE3=OFF and RINHASH_USE_NATIVE_BLAKE3=ON together. No FetchContent download, upstream C compilation, headers or linkage are required in that configuration. Internal BLAKE3 returns explicit success/failure; unsupported lengths fail without writing output when the oracle is absent. Public RinHash ABI and fixed input length remain unchanged.

All three external crypto providers can now be disabled together:

```sh
cmake -S . -B build-standalone -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON \\
  -DRINHASH_ENABLE_UPSTREAM_BLAKE3=OFF -DRINHASH_USE_NATIVE_BLAKE3=ON \\
  -DRINHASH_ENABLE_LIBARGON2=OFF -DRINHASH_USE_NATIVE_ARGON2D=ON \\
  -DRINHASH_ENABLE_OPENSSL=OFF -DRINHASH_USE_NATIVE_SHA3=ON \\
  -DRINHASH_ENABLE_OPENMP=OFF
cmake --build build-standalone --parallel
ctest --test-dir build-standalone --output-on-failure
```

OpenMP is separately optional. The default provider-enabled configuration remains unchanged. Oracle-only tests skip explicitly when unavailable; legacy vectors and cross-backend checks remain enabled. Standalone build, linkage audit and test execution are pending.
