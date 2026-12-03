# Roadmap
- [x] C ABI and CPU reference integration
- [x] API smoke tests written and executed (Linux, 2026-12-03 — see Progress log)
- [x] Pinned legacy Go oracle generator and C compatibility runner
- [x] Generate, independently review and commit known-answer vectors; execute compatibility suite (2026-12-03 — see Progress log)
- [ ] Build/test on Linux, Windows, macOS and ARM (Linux done 2026-12-03; Windows, macOS and ARM still pending)
- [ ] Audit dependency licenses and pin immutable versions
- [x] CPU/OS capability detection and preferred-backend query (executed Linux x86_64 2026-12-03 — see Progress log)
- [x] Native SSE2 fixed-length BLAKE3 stage and batch dispatch (executed Linux x86_64 2026-12-03, 771/771 vectors; performance validation pending)
- [x] Eight-lane AVX2 BLAKE3 stage and grouped batch dispatch (executed Linux x86_64 2026-12-03, 771/771 vectors; performance validation pending)
- [x] Sixteen-lane AVX-512F BLAKE3 stage and grouped batch dispatch (executed Linux x86_64 2026-12-03, 771/771 vectors; performance validation pending)
- [x] Four-lane AArch64 NEON BLAKE3 stage and grouped batch dispatch (NOT executed: x86_64 host, test skipped, no AArch64 cross compiler present; performance validation pending)
- [x] Per-worker Argon2d workspace reuse through dependency allocator callbacks (executed Linux x86_64 2026-12-03; workspace memory is now wiped with OPENSSL_cleanse on workspace close)
- [x] Native unkeyed BLAKE2b and Argon2 H-prime primitives (executed Linux x86_64 2026-12-03)
- [x] Native fixed-parameter Argon2d initialization, block fill, indexing and finalization (differential tests executed Linux x86_64 2026-12-03, 771/771 stage comparisons)
- [x] Integrate native Argon2d with per-worker scratch reuse and opt-in public dispatch (implementation complete; new execution pending)
- [ ] Validate native-enabled builds, benchmark, then decide default; retain independent libargon2 oracle
- [x] Experimental SSE2 BlaMka permutation, native-stage opt-in and differential tests (execution pending)
- [x] Experimental AVX2 four-way BlaMka permutation and differential tests (execution pending)
- [x] Experimental paired AVX-512F Argon2d permutation and differential tests (execution pending)
- [x] Experimental AArch64 NEON two-way BlaMka permutation and differential tests (execution pending)
- [ ] Unify native Argon2d stage selection with explicit CPU backend and validate all configurations;
- [ ] SHA3 native/SIMD stages; ARM32 and MSVC ARM64 NEON build support
- [ ] CUDA, HIP, OpenCL, Vulkan and Metal backends
- [x] Common batch ABI, scalar dispatch and capacity/overflow/error handling (executed Linux x86_64 2026-12-03)
- [x] Optional OpenMP CPU batch dispatch and explicit worker limit (executed Linux x86_64 2026-12-03, both OpenMP-on and OpenMP-off builds)
- [ ] GPU batch execution and device selection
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
