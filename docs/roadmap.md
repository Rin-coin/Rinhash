# Roadmap
- [x] C ABI and CPU reference integration
- [x] API smoke tests written and executed (Linux, 2026-12-03 — see Progress log)
- [x] Pinned legacy Go oracle generator and C compatibility runner
- [x] Generate, independently review and commit known-answer vectors; execute compatibility suite (2026-12-03 — see Progress log)
- [ ] Build/test on Linux, Windows, macOS and ARM (Linux done 2026-12-03; Windows, macOS and ARM still pending)
- [ ] Audit dependency licenses and pin immutable versions
- [x] CPU/OS capability detection and preferred-backend query (tests written; execution pending)
- [x] Native SSE2 fixed-length BLAKE3 stage and batch dispatch (execution and performance validation pending)
- [x] Eight-lane AVX2 BLAKE3 stage and grouped batch dispatch (execution and performance validation pending)
- [x] Sixteen-lane AVX-512F BLAKE3 stage and grouped batch dispatch (execution and performance validation pending)
- [x] Four-lane AArch64 NEON BLAKE3 stage and grouped batch dispatch (execution and performance validation pending)
- [x] Per-worker Argon2d workspace reuse through dependency allocator callbacks (tests written; execution pending)
- [x] Native unkeyed BLAKE2b and Argon2 H-prime primitives (tests written; execution pending)
- [x] Native fixed-parameter Argon2d initialization, block fill, indexing and finalization (differential tests written; execution pending)
- [ ] Execute independent stage and end-to-end vectors before enabling native Argon2d; scratch reuse and secure cleanup
- [ ] Native SIMD Argon2d and SHA3 stages; ARM32 and MSVC ARM64 NEON build support
- [ ] CUDA, HIP, OpenCL, Vulkan and Metal backends
- [x] Common batch ABI, scalar dispatch and capacity/overflow/error handling (new tests written; execution pending)
- [x] Optional OpenMP CPU batch dispatch and explicit worker limit (tests written; execution pending)
- [ ] GPU batch execution and device selection
- [ ] CPU parallel performance and cross-platform runtime validation
- [ ] Cross-backend tests, differential tests, sanitizers and fuzzing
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
