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

## Reusable CUDA sessions

Append MODE and TILE to the existing arguments. MODE defaults to oneshot,
which preserves the original baseline. session creates one CUDA session
outside the timed rounds and reports setup_ms separately. TILE=0 uses the
default 4096 cap; explicit caps up to 65536 are bounded by max_batch and
half of reported free VRAM. A request can span multiple tiles.

    ./build-cuda/rinhash_bench cuda 4096 10 1 0 session 0
    ./build-cuda/rinhash_bench cuda 65536 5 1 0 session 4096
    ./build-cuda/rinhash_bench cuda 65536 5 1 0 session 16384

Session measurements retain synchronous transfers, per-tile synchronization,
scratch clearing per request and host output staging; setup and destruction
are excluded. Compare with the same tile cap first. A larger tile is an
experiment, not a speed guarantee. Kernel-only timing remains pending.

## User-reported initial baseline, 2026-12-03

WSL, RTX 5060 Ti, standalone native Release build, SM 120; successful toolkit
version and exact checkout not supplied. CPU identified in prior conversation
as Core Ultra 9 285K; no affinity or actual thread count measurement.
Median rates (H/s), all output comparisons passed:

| CUDA batch | rounds | run 1 | run 2 |
|---:|---:|---:|---:|
| 256 | 10 | 41906.641 | 42722.195 |
| 1024 | 10 | 98212.796 | 97276.514 |
| 4096 | 10 | 149205.794 | 144967.945 |
| 16384 | 10 | 190093.495 | 192112.649 |
| 65536 | 5 | 207402.353 | 207403.992 |

| CPU backend | workers | batch | median H/s |
|---|---:|---:|---:|
| scalar | 1 | 4096 | 17019.084 |
| sse2 | 1 | 4096 | 16354.499 |
| avx2 | 1 | 4096 | 17416.966 |
| auto (avx2) | 1 | 4096 | 17311.585 |
| auto (avx2) | 8 | 4096 | 109907.944 |
| auto (avx2) | 16 | 4096 | 155845.868 |
| auto (avx2) | 24 | 4096 | 113433.947 |

CPU rounds=5. These are reported one-shot measurements, not independent
reruns. No claim of CPU/GPU concurrent throughput, power, or kernel-only rate.
