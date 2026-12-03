# CUDA stages

The first correctness-oriented BLAKE3 device stage handles exactly 80 input bytes and 32 output bytes per thread. It uses two compression blocks with explicit little-endian encoding and counter zero. The internal test launcher uses device 0, restores the previous device, bounds allocations to 65536 records, checks launch/synchronization/copy/free errors, and publishes host output only on success.

Configure with RINHASH_ENABLE_CUDA_STAGES=ON and a compatible CUDA toolkit/compiler. Set CMAKE_CUDA_ARCHITECTURES to architectures supported by that toolkit and the target device. CPU builds remain unchanged when disabled. The stage-only target does not define RINHASH_HAVE_CUDA or register a provider.

The optional CTest compares 4096 GPU results against native CPU BLAKE3 (and the upstream oracle if enabled), including all 640 single-bit input positions and launch tails. No GPU execution or performance results are recorded yet. Argon2d, SHA3, full device execution, bounded VRAM tiling and consensus tests remain pending.
