# CUDA stages

The first correctness-oriented BLAKE3 device stage handles exactly 80 input bytes and 32 output bytes per thread. It uses two compression blocks with explicit little-endian encoding and counter zero. The internal test launcher uses device 0, restores the previous device, bounds allocations to 65536 records, checks launch/synchronization/copy/free errors, and publishes host output only on success.

Configure with RINHASH_ENABLE_CUDA_STAGES=ON and a compatible CUDA toolkit/compiler. Set CMAKE_CUDA_ARCHITECTURES to architectures supported by that toolkit and the target device. CPU builds remain unchanged when disabled. The stage-only target does not define RINHASH_HAVE_CUDA or register a provider.

The optional CTest compares 4096 GPU results against native CPU BLAKE3 (and the upstream oracle if enabled), including all 640 single-bit input positions and launch tails. No GPU execution or performance results are recorded yet. Argon2d, SHA3, full device execution, bounded VRAM tiling and consensus tests remain pending.

## BLAKE2b and H-prime
Device helpers in blake2b.cuh implement unkeyed BLAKE2b with variable digest size (1..64 bytes), a 128-bit byte counter, final-block flag, and RFC 9106 H-prime chaining. The separate rh_cuda::b2 namespace prevents collisions with BLAKE3 helpers in a future fused kernel. The bounded test launcher supports input lengths through 1024 bytes and H-prime output through 1024 bytes. A test covers 11 input lengths, 3 BLAKE2b and 7 H-prime output sizes, 129 records each (14190 comparisons), including empty input and block-boundary lengths. This is CPU/GPU differential testing, not an independent new cryptographic oracle. Compilation and execution remain pending.

## Argon2d
The fixed v1 stage in argon2d.cuh implements H0, two H-prime initial blocks, BlaMka row and column permutations, data-dependent reference indexing, second-pass XOR and H-prime finalization. One thread owns 64 consecutive 1024-byte blocks in global memory; one local block holds the permutation state. The stage launcher tiles at 256 records (16 MiB scratch), reuses the allocation, attempts scratch clearing before freeing, and restores the calling thread device. A failed runtime cannot guarantee device memory clearing. All output is staged until success. Tests compare 771 inputs against native CPU and optional libargon2, including launch/tile boundaries. No measured performance or successful CUDA compilation is claimed. Warp cooperation and coalesced layout are future optimizations.

## SHA3-256
The device-only rh_cuda::s3::hash32 helper uses explicit little-endian encoding, 136-byte rate, suffix 0x06 and final rate bit, followed by 24 Keccak-f[1600] rounds. One thread per input, 128 threads per block, bounded stage-only host launcher (65536 records). All three device stages now have source implementations but are not yet joined into a public provider. Tests cover 4096 CPU comparisons, optional OpenSSL comparisons, all 256 single-bit positions, launch tails, output sentinels and exact host in-place operation. CUDA compilation and execution remain pending.

## Full provider (experimental)
Enable RINHASH_ENABLE_CUDA=ON to register the fused on-device pipeline. RINHASH_ENABLE_CUDA_STAGES=ON independently enables stage tests. Both default OFF. Use CMAKE_CUDA_ARCHITECTURES matching the toolkit and hardware. The provider enumerates CUDA runtime devices, supports explicit device indices, allocates bounded reusable scratch tiles, performs all cryptographic stages on the GPU and copies only final digests back. The common provider dispatcher publishes output atomically. A 771-vector public API test runs on each enumerated device. Source implementation only: compilation, real-device tests and performance validation are pending.

## Validation update (2026-12-03)
User-reported WSL RTX 5060 Ti SM 120 execution passed all five CUDA tests, including all 771 legacy vectors. See docs/roadmap.md for exact scope and limitations. Earlier pending statements describe the initial implementation. End-to-end throughput measurement is now available via the optional rinhash_bench target; no benchmark values are yet recorded.
