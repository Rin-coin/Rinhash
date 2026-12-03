# Benchmarks

Configure with -DRINHASH_BUILD_BENCHMARKS=ON (independent of BUILD_TESTING).
Build target rinhash_bench. CLI:

    rinhash_bench BACKEND [BATCH=4096] [ROUNDS=5] [WORKERS=1] [DEVICE=0]

CPU backends: auto, scalar, sse2, avx2, avx512, neon. GPU backends:
cuda, hip, opencl, vulkan, metal (only compiled and usable providers work).
GPU runs require workers=1; CPU runs require device=0.

Examples (Linux/WSL):
    ./build-cuda/rinhash_bench cuda 4096 10 1 0
    ./build-cuda/rinhash_bench cuda 65536 5 1 0
    ./build-cuda/rinhash_bench auto 4096 5 1
    ./build-cuda/rinhash_bench auto 4096 5 24

The tool generates deterministic packed inputs, computes all expected digests
using the scalar public API outside timing, and checks every output byte after
each timed call. A monotonic clock measures the full synchronous API call.
The first call is reported separately (including any lazy runtime initialization).
Subsequent rounds include all allocation, host/device transfer, kernel,
synchronization, cleanup and common output staging overhead. First call is not
guaranteed to represent a cold driver or OS cache. No GPU kernel-only rate is
claimed. Median batch time, min/max and aggregate throughput are reported.
The reference computation can take substantial time for large batches.

Record git revision, CMake options, compiler and driver versions, hardware,
batch, rounds, workers, device and results for reproducibility. Compare
identical settings before/after optimization; do not infer hash rates from
CTest durations. Repeat at several batch sizes. Memory and power instrumentation,
persistent context and kernel-only timing remain pending.
