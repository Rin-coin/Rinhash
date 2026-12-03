# Roadmap
- [x] C ABI and CPU reference integration
- [x] API smoke tests written and executed (Linux, 2026-12-03 — see Progress log)
- [x] Pinned legacy Go oracle generator and C compatibility runner
- [x] Generate, independently review and commit known-answer vectors; execute compatibility suite (2026-12-03 — see Progress log)
- [ ] Build/test on Linux, Windows, macOS and ARM (Linux done 2026-12-03; Windows, macOS and ARM still pending)
- [ ] Audit dependency licenses and pin immutable versions (picture changed 2026-12-03: libargon2, OpenSSL and upstream BLAKE3 are all optional and a zero-crypto-dependency standalone build now exists and was executed — see Progress log; the license audit itself has still not been performed)
- [x] CPU/OS capability detection and preferred-backend query (executed Linux x86_64 2026-12-03 — see Progress log)
- [x] Native SSE2 fixed-length BLAKE3 stage and batch dispatch (executed Linux x86_64 2026-12-03, 771/771 vectors; performance validation pending)
- [x] Eight-lane AVX2 BLAKE3 stage and grouped batch dispatch (executed Linux x86_64 2026-12-03, 771/771 vectors; performance validation pending)
- [x] Sixteen-lane AVX-512F BLAKE3 stage and grouped batch dispatch (executed Linux x86_64 2026-12-03, 771/771 vectors; performance validation pending)
- [x] Four-lane AArch64 NEON BLAKE3 stage and grouped batch dispatch (NOT executed: x86_64 host, test skipped, no AArch64 cross compiler present; performance validation pending)
- [x] Per-worker Argon2d workspace reuse through dependency allocator callbacks (executed Linux x86_64 2026-12-03; workspace memory is wiped on workspace close — originally with OPENSSL_cleanse, since f3cc49f5 with the internal fixed-work wipe)
- [x] Native unkeyed BLAKE2b and Argon2 H-prime primitives (executed Linux x86_64 2026-12-03)
- [x] Native fixed-parameter Argon2d initialization, block fill, indexing and finalization (differential tests executed Linux x86_64 2026-12-03, 771/771 stage comparisons)
- [x] Integrate native Argon2d with per-worker scratch reuse and opt-in public dispatch (executed Linux x86_64 2026-12-03 — see Progress log; native-enabled builds pass the full suite and all 771 vectors through the public API)
- [x] Validate native-enabled builds, benchmark, then decide default; retain independent libargon2 oracle (validated and benchmarked Linux x86_64 2026-12-03 — decision: keep libargon2 as the default and native as opt-in until cross-platform validation exists; see Progress log)
- [x] Experimental SSE2 BlaMka permutation, native-stage opt-in and differential tests (executed Linux x86_64 2026-12-03: 4096 permutations and 771 Argon2d stage comparisons passed)
- [x] Experimental AVX2 four-way BlaMka permutation and differential tests (executed Linux x86_64 2026-12-03: 4096 permutations and 771 Argon2d stage comparisons passed)
- [x] Experimental paired AVX-512F Argon2d permutation and differential tests (executed Linux x86_64 2026-12-03: 8192 permutations (4096 pairs) and 771 Argon2d stage comparisons passed)
- [x] Experimental AArch64 NEON two-way BlaMka permutation and differential tests (NOT executed: x86_64 host, test skipped with return code 77, no AArch64 cross compiler present)
- [x] Unify native Argon2d stage selection with explicit CPU backend (executed Linux x86_64 2026-12-03 — dispatch tests pass in all configurations; see Progress log)
- [ ] Revalidate native-enabled builds after unified dispatch, including ARM and backend-specific performance (x86_64 revalidation executed 2026-12-03 — see Progress log; ARM execution and backend-specific performance still pending, so this item stays open)
- [x] Native fixed-length SHA3-256 and Keccak-f[1600] with opt-in dispatch and oracle tests (executed Linux x86_64 2026-12-03: 4096 OpenSSL-oracle comparisons passed)
- [x] Two-lane SSE2 SHA3-256 and opt-in SSE2 batch integration (executed Linux x86_64 2026-12-03: 4096 paired inputs plus tail/in-place checks passed)
- [x] Four-lane AVX2 SHA3-256 and eight-record batch integration (executed Linux x86_64 2026-12-03: 4096 inputs plus all tails and in-place checks passed)
- [x] Eight-lane AVX-512F SHA3-256 and sixteen-record batch integration (executed Linux x86_64 2026-12-03: 4096 inputs plus all tails and in-place checks passed)
- [x] Two-lane AArch64 NEON SHA3-256 and four-record batch integration (NOT executed: x86_64 host, test skipped with return code 77)
- [x] Consolidate SHA3 grouped dispatch and selection tests (executed Linux x86_64 2026-12-03: rinhash_sha3_dispatch passes in default, native and standalone configurations)
- [x] Validate all native SHA3 paths, including full legacy vectors and performance (validated Linux x86_64 2026-12-03: every x86 SHA3 path compared against the OpenSSL oracle, full 771 legacy vectors pass with native SHA3 dispatched, sequential perf spot-check recorded — see Progress log; NEON SHA3 not executed anywhere yet)
- [x] Fixed-80-byte native scalar BLAKE3, upstream oracle and fully native end-to-end test (executed Linux x86_64 2026-12-03: 4096 upstream-oracle comparisons passed; fully native end-to-end test verifies all 771 vectors)
- [x] Optional libargon2 build dependency with explicit native-only configuration and oracle-aware tests (executed Linux x86_64 2026-12-03 as part of the standalone configuration; oracle-aware tests skip/pass exactly as designed — see Progress log)
- [x] Internal explicit memory wipe and fixed-work digest equality, replacing OpenSSL utility calls (executed Linux x86_64 2026-12-03: rinhash_memory passes in all configurations; machine-code audit of the wipe/equality primitives still pending)
- [x] Make OpenSSL SHA3 oracle optional and retain independent validation (executed Linux x86_64 2026-12-03 in the standalone configuration)
- [x] Make upstream BLAKE3 oracle optional and add standalone CPU build configuration (executed Linux x86_64 2026-12-03 in the standalone configuration)
- [x] Execute standalone CPU build, legacy consensus suite and linkage audit; compare provider-enabled configuration (executed Linux x86_64 2026-12-03 — see Progress log)
- [ ] ARM32 and MSVC ARM64 NEON build support
- [ ] CUDA, HIP, OpenCL, Vulkan and Metal backends
- [x] Common batch ABI, scalar dispatch and capacity/overflow/error handling (executed Linux x86_64 2026-12-03)
- [x] Optional OpenMP CPU batch dispatch and explicit worker limit (executed Linux x86_64 2026-12-03, both OpenMP-on and OpenMP-off builds)
- [x] GPU common provider dispatch, device enumeration and atomic staging API (implementation and synthetic tests added; execution pending)
- [x] CUDA fixed-length BLAKE3 device primitive and stage-only differential test target (RTX 5060 Ti user-reported execution passed; see Progress log)
- [x] CUDA BLAKE2b/H-prime device primitives and bounded stage differential tests (RTX 5060 Ti user-reported execution passed; see Progress log)
- [x] CUDA fixed-parameter Argon2d device stage, bounded scratch tiling and differential test (RTX 5060 Ti user-reported execution passed; see Progress log)
- [x] CUDA fixed-length SHA3-256 / Keccak-f[1600] device stage and differential test (RTX 5060 Ti user-reported execution passed; see Progress log)
- [x] Experimental CUDA full device pipeline, provider registration and bounded memory tiling (RTX 5060 Ti user-reported public API test passed; see Progress log)
- [x] CUDA real device execution and full legacy consensus verification on RTX 5060 Ti (user-reported 771/771; see Progress log)
- [ ] CUDA performance validation and other GPU generations
- [x] Public API CPU/GPU throughput benchmark implementation (execution pending)
- [ ] GPU memory tiling, multi-device scheduling and asynchronous execution
- [ ] CPU parallel performance and cross-platform runtime validation
- [ ] Cross-backend tests, differential tests, sanitizers and fuzzing (x86 cross-backend vector runs, the Argon2d differential test and an ASan/UBSan run executed clean on Linux x86_64 2026-12-03; fuzzing not done, NEON backend not executed — see Progress log)
- [ ] C++, Go, Rust and Python bindings
- [ ] Throughput, latency, memory and power benchmarks
- [ ] Independent security and consensus review before production use

## Progress log

### 2026-12-03 — Known-answer vectors generated, independently reviewed, compatibility suite executed (Linux)

Platform: Ubuntu 24.04.5 LTS, Linux x86_64, GCC 13.3.0, CMake 3.28.3,
OpenSSL 3.0.13, system libargon2 (20190702), Go 1.23.4.
Work performed under the rincoin-official name.

- Build (Release, testing on, vectors file set):
  `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DRINHASH_VECTOR_FILE=tests/consensus_vectors/v1-vectors.txt`
  then `cmake --build build --config Release` — succeeded.
  (On this machine the libargon2 development header/library were supplied
  from a local deps directory because the `libargon2-dev` package was not
  installed; the library code itself is the system libargon2.)
- API smoke test: `ctest --test-dir build -C Release --output-on-failure`
  — `rinhash_api` passed.
- Vector generation: `python3 tests/consensus_vectors/generate.py tests/consensus_vectors/v1-vectors.txt`
  produced 771 vectors from the pinned legacy Go oracle
  (Rin-coin/go-rinhash @ cafd6281782aae271279a7d8be257ecb1f5c5bde; the
  generator itself verifies the checkout revision). The committed file is
  `tests/consensus_vectors/v1-vectors.txt` (174,246 bytes,
  SHA-256 087fd9a506537ae6cd2448730ff097a0172f5a55483d23e45e8c19cbf2306b2a).
- Independent review: every one of the 771 vectors was recomputed with a
  completely independent Python implementation (pip `blake3` package,
  `argon2-cffi` low-level Argon2d version 0x13 with the documented
  parameters, `hashlib.sha3_256`) — 771/771 matched the oracle output
  byte-for-byte, 0 mismatches.
- Compatibility suite: `rinhash_legacy_vectors` passed under ctest, and
  `./build/rinhash_vector_test tests/consensus_vectors/v1-vectors.txt`
  printed `Verified 771 vectors`. Total: 2/2 ctest tests passed.

This completes the known-answer vector item for the CPU reference on
Linux only. It does not establish Windows/macOS/ARM builds, cross-backend
or cross-platform equality, or production readiness.

### 2026-12-03 — Batch/SIMD/native-Argon2d test execution, end-to-end native vectors, secure cleanup (Linux)

Base: remote main 9a6fecac1df39a33943feecc246db3be6e74a299.
Platform: Ubuntu 24.04, Linux x86_64, GCC 13.3.0, CMake 3.28.3,
OpenSSL 3.0.13, system libargon2 (header/library supplied from a local
deps directory because `libargon2-dev` is not installed; the library
code itself is the system libargon2). Host CPU flags include sse2,
ssse3, sse4_1, sse4_2, avx, avx2, avx512f, avx512bw and avx512vl, so the
SSE2, AVX2 and AVX-512F backends genuinely executed here. The NEON
backend did not: this is an x86_64 host, its vector test was skipped
(return code 77), and no AArch64 cross compiler is installed.
Work performed under the rincoin-official name.

- Configurations built (all with `-DBUILD_TESTING=ON`):
  Release with OpenMP (default), Release with
  `-DRINHASH_ENABLE_OPENMP=OFF`, and a Debug ASan/UBSan build
  (`-fsanitize=address,undefined`). Configure used
  `-DARGON2_INCLUDE_DIR=/tmp/rinhash-deps/include
  -DARGON2_LIBRARY=/tmp/rinhash-deps/lib/libargon2.so` plus the
  FetchContent BLAKE3 source from the first build.
- Full suite in every configuration: 13 ctest tests, 12 passed and
  `rinhash_neon_vectors` skipped. Passing tests: `rinhash_api`,
  `rinhash_legacy_vectors`, `rinhash_batch`, `rinhash_parallel`,
  `rinhash_features`, `rinhash_sse2_vectors`, `rinhash_avx2_vectors`,
  `rinhash_avx512_vectors`, `rinhash_workspace`, `rinhash_blake2b`,
  `rinhash_argon2d_native`, `rinhash_argon2d_e2e`.
- Each x86 backend vector run printed `Verified 771 vectors` (scalar,
  SSE2, AVX2 and AVX-512F, via the batch API against the committed
  `tests/consensus_vectors/v1-vectors.txt`).
- Native Argon2d stage differential test printed
  `771 native Argon2d stage comparisons passed` — the native stage
  matches the libargon2-backed stage on 771 deterministic inputs.
- New committed test `rinhash_argon2d_e2e`
  (`tests/consensus_vectors/argon2d_e2e_test.c`) substitutes the native
  Argon2d stage into the full BLAKE3 -> Argon2d -> SHA3-256 pipeline
  and verifies all 771 committed end-to-end vectors
  (`Verified 771 end-to-end vectors via native Argon2d`).
- ASan/UBSan run (with leak detection on): all executed tests passed,
  no sanitizer or leak reports.
- Secure cleanup implemented in this change: the native Argon2d
  routine now wipes its 64 KiB scratch and its stack seed/parameter
  buffers with `OPENSSL_cleanse` before freeing/returning, and
  `rh_argon_workspace_end` wipes the reused Argon2 workspace before
  freeing it. Previously neither buffer was wiped.
- Enable decision: native Argon2d is still NOT dispatched by the
  public API, deliberately. There is no enable switch in the codebase,
  and `rh_argon2d_native` allocates its scratch with `malloc` per call
  instead of using the per-worker `rh_argon_workspace` allocator that
  the batch path relies on. Enabling it as-is would bypass scratch
  reuse. Remaining step before enabling: give the native routine a
  workspace-backed scratch allocation (with the wipe-on-release
  behaviour above), then re-run the stage differential, end-to-end
  and full vector suites with the native path dispatched.

This does not establish Windows/macOS/ARM builds, NEON execution,
performance, GPU backends, or production readiness.

### 2026-12-03 — Native dispatch integration and BlaMka permutations executed, native-vs-oracle benchmark, default decision (Linux)

Base: remote main 540a0e8d3c0e38f0a6bed6fabdbe4a7295dea063.
Platform: Ubuntu 24.04, Linux x86_64 (AMD EPYC 9D25, 4 vCPUs visible,
shared host), GCC 13.3.0, CMake 3.28.3, OpenSSL 3.0.13, system
libargon2 (header/library supplied from a local deps directory
because `libargon2-dev` is not installed; the library code itself is
the system libargon2). Host CPU flags include sse2, avx2, avx512f,
avx512bw and avx512vl, so the SSE2, AVX2 and AVX-512F BlaMka
permutations genuinely executed here. NEON did not: both NEON tests
were skipped (return code 77) in every configuration.
Work performed under the rincoin-official name, with explicit user
approval to execute the five new commits (6f600f31..540a0e8d).

- What the new commits do (inspected before running): public dispatch
  is opt-in via the CMake option `RINHASH_USE_NATIVE_ARGON2D`
  (default OFF), which routes `rh_argon2d()` to the native routine;
  native scratch now goes through the shared per-worker thread-local
  scope (`rh_argon_scratch_acquire`/`rh_argon_scratch_release`, wiped
  with `OPENSSL_cleanse` on release), and the libargon2 stage is
  retained as `rh_argon2d_oracle` for differential tests. The BlaMka
  permutation is selected at compile time in native.c by precedence
  AVX-512F > AVX2 > SSE2 > NEON > scalar, each gated by its own
  `RINHASH_USE_ARGON2D_*` opt-in option (default OFF).
- Configurations built (all Release, `-DBUILD_TESTING=ON`, vectors
  file set, same deps flags as the previous entry): (1) default
  (libargon2, OpenMP on), (2) native scalar permutation, (3) native
  with SSE2 permutation only, (4) native with AVX2 permutation only,
  (5) native with SSE2+AVX2+AVX-512F permutations, (6) configuration
  (5) with `-DRINHASH_ENABLE_OPENMP=OFF`, (7) configuration (5) as a
  Debug ASan/UBSan build (`-fsanitize=address,undefined`, leak
  detection on).
- Full suite in every configuration: 17 ctest tests, 15 passed and
  2 skipped (`rinhash_neon_vectors`, `rinhash_argon2d_neon`).
  Passing: `rinhash_api`, `rinhash_legacy_vectors`, `rinhash_batch`,
  `rinhash_parallel`, `rinhash_features`, `rinhash_sse2_vectors`,
  `rinhash_avx2_vectors`, `rinhash_avx512_vectors`,
  `rinhash_workspace`, `rinhash_blake2b`, `rinhash_argon2d_native`,
  `rinhash_argon2d_e2e`, `rinhash_argon2d_sse2`,
  `rinhash_argon2d_avx2`, `rinhash_argon2d_avx512`. The ASan/UBSan
  run produced no sanitizer or leak reports.
- Because `rinhash_legacy_vectors` exercises the public API, its
  pass in the native configurations (2)-(7) means the end-to-end
  RinHash with native Argon2d dispatched still matches all 771
  committed vectors; `rinhash_vector_test` also printed
  `Verified 771 vectors` when run directly in those builds.
- BlaMka differential tests run directly: SSE2 and AVX2 each printed
  `4096 permutations and 771 Argon2d comparisons passed`; AVX-512F
  printed `8192 permutations and 771 Argon2d comparisons passed`
  (4096 permutation pairs). All comparisons are against the native
  scalar permutation and the independent libargon2 oracle.
- Benchmark (small, indicative only; a throwaway timing harness
  linked against each Release build, not a committed benchmark
  suite — the full benchmarks roadmap item stays unchecked).
  Single-hash: 2000 sequential `rinhash_compute` calls. Batch:
  `rinhash_compute_batch_parallel` with the scalar BLAKE3 backend,
  1000 packed inputs x 20 rounds, 4 workers. Two runs; the shared
  host throttles visibly, so absolute numbers vary widely between
  runs and only the within-run ratios are meaningful:
  - libargon2 default: run 1: 211.6 us/hash (4726 H/s), batch
    5960 H/s. Run 2: 787.1 us/hash (1271 H/s), batch 2894 H/s.
  - native, scalar permutation: run 1: 165.8 us/hash (6032 H/s),
    batch 6352 H/s. (Measured in run 1 only.)
  - native, AVX-512F permutation selected: run 1: 101.9 us/hash
    (9816 H/s), batch 9514 H/s. Run 2: 508.5 us/hash (1967 H/s),
    batch 5400 H/s.
  Native was faster than the libargon2 path in every run
  (single-hash ratio ~1.3x with the scalar permutation, ~1.6-2.1x
  with the AVX-512F permutation; batch ratio ~1.6-1.9x), and all
  builds produced identical digests.
- Default decision: KEEP libargon2 as the default and native
  Argon2d as opt-in (`RINHASH_USE_NATIVE_ARGON2D` stays OFF by
  default). Rationale: native is fully validated and faster on
  this Linux x86_64 host, but validation exists on exactly one
  platform — Windows, macOS and ARM builds are still untested and
  the NEON native path has never executed anywhere — and the
  benchmark comes from a single throttled shared host. Flipping
  the consensus-path default on that evidence would be premature.
  Revisit the decision once cross-platform builds/tests and NEON
  execution exist. The libargon2 oracle is retained in all builds.
- Stage-selection unification (roadmap item above) was assessed
  and deliberately NOT implemented in this change: see the item
  text for the precise remaining work.

This does not establish Windows/macOS/ARM builds, NEON execution,
a full benchmark suite, GPU backends, or production readiness.

### 2026-12-03 — Unified dispatch, native SHA3, native BLAKE3 and standalone build executed (Linux)

Base: remote main 267a3951cd94b630003ff2a6cfc883762795d220.
Platform: Ubuntu 24.04, Linux x86_64 (shared host, 4 vCPUs), GCC 13.3.0,
CMake 3.28.3, OpenSSL 3.0.13, system libargon2 (header/library from a
local deps directory; `libargon2-dev` is not installed). Host CPU flags
include sse2, avx2 and avx512f, so all x86 backends genuinely executed.
NEON did not execute anywhere: its three tests skip (return code 77).
Work performed under the rincoin-official name, with explicit user
approval to execute the twelve new commits (5a90f14a..267a3951).

- Configurations built (all `-DBUILD_TESTING=ON`, out-of-tree build
  dirs under /tmp/rb): (a) default full-dependency Release (oracle
  stages dispatched), (b) native-enabled Release (native Argon2d,
  native SHA3 and native BLAKE3 dispatched, SSE2/AVX2/AVX-512F
  Argon2d permutations and SHA3 lanes opted in), (c) standalone
  Release (all three optional dependencies OFF, native stages
  dispatched), (d) native-enabled Debug ASan/UBSan
  (`-fsanitize=address,undefined`, leak detection on).
- Results: every configuration runs 30 ctest tests with 0 failures.
  (a), (b) and (d): 24 passed, 6 skipped — the three NEON tests and
  the three `*_no_oracle` tests, which correctly skip while their
  oracle is present. (c) standalone: 24 passed, 6 skipped — the three
  NEON tests and the three oracle-comparison tests
  (`rinhash_argon2d_native`, `rinhash_sha3_native`,
  `rinhash_blake3_native`), while the three `*_no_oracle` tests now
  pass. Skip semantics verified from source and behaviour: an absent
  oracle makes the oracle test return 77 (registered
  SKIP_RETURN_CODE) and print why; nothing silently passes.
  The ASan/UBSan run produced no sanitizer or leak reports.
- Native SHA3 validation: scalar native SHA3-256 passed 4096
  comparisons against the independent OpenSSL oracle; SSE2 (4096
  paired inputs), AVX2 and AVX-512F (4096 inputs each, all tails and
  in-place checks) passed against the same oracle;
  `rinhash_sha3_dispatch` passes in all configurations. With native
  SHA3 dispatched (configuration b), `rinhash_legacy_vectors` passes,
  so all native SHA3 paths are validated including the full legacy
  vectors.
- Unified dispatch revalidation (x86_64 part): after the unified CPU
  backend selection landed, the native-enabled configuration (b)
  passes the full suite and `rinhash_vector_test` prints
  `Verified 771 vectors` through the public API; the Argon2d and
  SHA3 dispatch tests pass. ARM revalidation is still outstanding,
  so that roadmap item stays open.
- Native BLAKE3: 4096 comparisons against the upstream oracle
  passed; the fully native end-to-end test
  (`rinhash_native_e2e`) verifies all 771 committed vectors and
  passes in every configuration, including standalone.
- Standalone linkage audit: in configuration (c),
  `ldd rinhash_vector_test` shows only `libgomp`, `libc` and the
  loader — no `libcrypto`, no `libargon2`, no upstream BLAKE3 — and
  the link line for `librinhash.a` consumers contains no oracle
  library. The standalone binary prints `Verified 771 vectors`.
  Compared against the provider-enabled configuration (a): identical
  pass/skip profile modulo the oracle/no-oracle test swap above.
- Performance spot-check (indicative only; sequential public-API
  timing of the 771-vector run, median of 5, shared throttled host —
  ratios only): default (libargon2) 159.5 us/hash, native-enabled
  183.5 us/hash, standalone 188.1 us/hash. On the sequential scalar
  path the native Argon2d stage is therefore roughly 0.85x the
  libargon2 path in this spot-check; this does not contradict the
  earlier batch-mode benchmark (grouped dispatch is where the native
  permutations pay off) and does not change the standing decision:
  libargon2 remains the default, native remains opt-in.
- Dependency picture: all three external crypto dependencies are
  now optional and the standalone build needs none of them, which
  shrinks the license-audit surface to the opt-in oracle
  configuration. The audit item itself remains open — no license
  audit was performed in this run.

This does not establish Windows/macOS/ARM builds, NEON execution,
GPU backends, bindings, a full benchmark suite, fuzzing, or
production readiness.

### 2026-12-03 — User-reported RTX 5060 Ti CUDA validation (WSL)

The user supplied CMake/CTest console output for the CUDA-enabled standalone Release build (SM 120, all three external crypto dependencies disabled, all native stages enabled). Initial configuration failed with nvcc 12.0.140 because compute_120 was unsupported; subsequent build succeeded. The exact successful toolkit version and checkout SHA were not included in the successful log. Full suite reported 36 tests, zero failures, 3.24 s; skip count not supplied. A separate verbose CUDA run explicitly executed all five tests with no skips or failures:

- Provider: NVIDIA GeForce RTX 5060 Ti, 771 legacy vectors matched, 0.39 s.
- BLAKE3: 4096 inputs and launch tails matched CPU, 0.22 s.
- BLAKE2b/H-prime: 14190 CPU comparisons, 0.36 s.
- Argon2d: 771 inputs, launch and tile tails matched CPU, 0.34 s.
- SHA3: 4096 inputs, launch tails and in-place operation matched CPU, 0.26 s.

CUDA-only CTest total 1.64 s. These are user-supplied execution results, not independent reruns or throughput measurements. Native CPU comparisons in the standalone build are not independent external crypto oracles; the provider test compares committed legacy vectors. Other devices, driver combinations, larger full-provider tiles, sanitizers and performance remain unverified.

### Reusable GPU session and baseline
- [x] Record user-reported initial one-shot baseline: CUDA 207.403 kH/s at 65536 records (two-run median-rate mean); CPU AUTO 155.846 kH/s at 4096 records / 16 requested workers. See benchmarks/README.md.
- [x] Explicit reusable CUDA session API, retained stream/device buffers/host staging, configurable tile cap, benchmark mode and lifecycle tests (source implementation; build and device execution pending).
- [ ] Measure session speedup at equal tile cap, sweep tile caps, profile kernel/transfer/clear overhead.
- [ ] Warp-cooperative Argon2d, coalesced layout, occupancy tuning and heterogeneous CPU scheduling.

### CUDA session profiling
- [x] Record reported session sweep: best observed 350.004 kH/s at requested tile 8192; same-cap session did not demonstrate a speedup.
- [x] Add opt-in event phase timing, actual tile/resource snapshot and benchmark profile mode; extend session tests (implementation only; compilation and execution pending).
- [ ] Repeat sweeps, investigate event breakdown and actual tile sizes; choose reproducible candidates.
- [ ] Implement verified automatic tile/block-size tuning and cache invalidation.

### Launch geometry tuning
- [x] User-reported profiling build: 29 passed, 9 skipped, no failures; session verification and event timing executed on RTX 5060 Ti. Best uninstrumented rate 364.460 kH/s (actual tile 7168). See benchmarks/README.md.
- [x] Explicit block geometry (32/64/128/256) for session and profiled launch, occupancy-based eligibility check, bounded verified CLI tuning sweep (implementation only, execution pending).
- [ ] Repeat selected configurations, add library-level tuning/cache only after validation.
- [ ] Implement cooperative Argon2d kernels and compare against scalar-thread geometry.

### Cooperative Argon2d stage
- [x] Record user-reported 24-candidate launch sweep, best 372.085 kH/s at tile 6144/block 256. 29 tests passed, 9 skipped, zero failures.
- [x] Experimental 4/8/16/32-thread groups for independent Argon2d hashes, group-private shared permutation block, coalesced contiguous word load/store within groups, explicit subgroup synchronization, leader-only H-prime initialization/finalization. Stage-only differential tests extended to all widths (source implementation; compilation and device execution pending).
- [ ] Validate all cooperative widths on real hardware, including sanitizer/race checks and tail groups.
- [ ] Integrate verified cooperative variants into session provider, report resources and benchmark/tune across kernel variants.
- [ ] Optimize shared bank conflicts, shuffle/register permutation and cooperative H-prime; compare throughput before default changes.

### Cooperative provider integration
- [x] User-reported RTX 5060 Ti stage tests: widths 1/4/8/16/32 each matched 771 CPU inputs and launch/tile tails; CTest 29 passed, 9 skipped, zero failures (6.44 s), standalone Argon2d 0.53 s. Clock skew warnings persisted. No sanitizer evidence.
- [x] Opt-in cooperative fused pipeline through variant session constructor, geometry-aware dynamic shared allocation and occupancy queries, normal/profile launch, verified CLI sweep and full legacy vector test extension (source only; compilation and execution pending).
- [ ] Verify integrated variants, collect resource and throughput data, run Compute Sanitizer.
- [ ] Optimize bank conflicts, register/shuffle permutation and leader-only H-prime bottleneck.

### Register/shuffle permutation experiment
- [x] User-reported integrated provider validation: 19 eligible geometries matched 771 legacy vectors in normal/profile modes; 4/256 rejected; 29 CTest passed, 9 skipped, zero failed (4.20 s). 114 of 120 tuning candidates verified. Best 553.183 kH/s at width 16, tile 12288, block 128 (three rounds).
- [x] Independent shuffle16 stage experiment: eight logical words per thread, half-warp G exchanges and three-bit butterfly transpose; no shared permutation block. Leader-only H-prime unchanged. CPU differential/tail tests added; CUDA compilation and execution pending.
- [ ] Validate shuffle16 on hardware and Compute Sanitizer; compare resources and speed against shared16 before adopting.
- [ ] Integrate shuffle16 as explicit provider variant; optimize duplicated G work and H-prime; expand tile search beyond 12288 for cooperative variants.

### Shuffle16 provider and expanded tuning
- [x] User-reported RTX 5060 Ti shuffle16 stage validation: all six variants matched 771 inputs and tails; 29 tests passed, 9 skipped, zero failures (5.75 s); verbose Argon2d 0.55 s. Clock skew warnings persisted.
- [x] Explicit permutation constructor and fused shuffle16 kernel, shared16 baseline retained, selected-kernel resource and profile path, legacy vectors extended (source implementation; build/device execution pending).
- [x] CLI comparison and expanded search for shared16/shared32/shuffle16, up to 204 candidates, tile caps through 65536.
- [ ] Validate integrated shuffle16, measure full pipeline, run sanitizer, confirm best candidates in fresh processes.
- [ ] Reduce duplicate G arithmetic and leader-only H-prime costs; use measured results to guide adoption.

### Second-generation permutation experiments
- [x] Record user-reported integrated shuffle16 correctness (all four block sizes) and comparative throughput; shared16 best standalone observation 597.218 kH/s (tile32768/block128); shuffle16 best standalone 501.351 kH/s.
- [x] Add shuffle16_v2 role-owned G updates (one lane performs each logical update, all lanes shuffle), and shared16 XOR-swizzled temporary permutation layout. Preserve original variants; stage-only CPU differential/tail tests added. Build/device validation pending.
- [ ] Verify both variants, integrate opt-in provider selection and measure; profile shared-bank conflicts before claiming improvement. Shuffle V2 exchanges more values and may be slower despite reduced logical arithmetic.
- [ ] Optimize leader-only BLAKE2b/H-prime and global-memory traffic; maintain consensus vectors.

### Second-generation provider integration
- [x] User-reported stage validation: all eight variants matched 771 inputs and tails; 29 passed, 9 skipped, zero failed (4.79 s), verbose Argon2d 0.58 s. Clock skew warnings remain.
- [x] Integrate SHUFFLE16_V2 and SWIZZLE16 with explicit API, normal/profile paths, resource diagnostics and legacy vectors; full tune 292 candidates, focused tune16 176 candidates (source only).
- [ ] Device validation, performance comparison and Compute Sanitizer.
- [ ] Optimize leader-only BLAKE2b/H-prime and local arrays.

### Direct H-prime scratch I/O
- [x] Record second-generation provider results: 31 eligible geometries validated, all 176 tune16 candidates verified; swizzle best observed 635.768 kH/s at tile49152/block128. Shared16 627.467 kH/s and swizzle16 624.566 kH/s at tile32768/block128 (ten rounds).
- [x] Add direct16 and swizzle_direct16 stage experiments. Initial H-prime writes directly into the first two scratch blocks; final H-prime reads the last block directly. Remove explicit 1024-byte temporary arrays in these helpers, preserving CUDA little-endian representation and baseline implementations.
- [ ] Compile/device differential and sanitizer verification of both variants; integrate explicit provider selection and compare compiler local bytes, registers and speed. Direct byte accesses may have a different cost from staged word copies.
- [ ] Specialize fixed-length BLAKE2b compression/H-prime and cooperative initialization/finalization; the generic BLAKE2b state remains in direct variants.

### Direct H-prime provider integration
- [x] User-reported all ten Argon2d stage variants matched 771 CPU inputs and tails (7710 base comparisons). CTest 29 passed, 9 skipped, zero failed (6.36 s); verbose Argon2d 0.72 s. Clock skew warnings persist.
- [x] Explicit DIRECT16 and SWIZZLE_DIRECT16 fused kernels, common normal/profile paths and resource diagnostics, full legacy vector validation extension; existing defaults preserved (source implementation).
- [x] Full tune up to 380 candidates, tune16 up to 264, tunedirect up to 176; candidate logs include registers, local bytes, active blocks, dynamic shared bytes and device buffer allocation.
- [ ] Compile and verify integrated variants on device, compare local memory and throughput, run Compute Sanitizer.
- [ ] Specialize fixed-length BLAKE2b/H-prime and investigate cooperative initialization/finalization based on results.
