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

## Opt-in CUDA event profiling
Use profile mode with the same arguments as session mode:
    ./build-cuda/rinhash_bench cuda 65536 5 1 0 profile 8192
Reports actual allocated tile, buffer bytes, compiler-reported register/local
and static shared storage, and predicted active blocks per SM. Occupancy
prediction is not measured utilization. Per-round CUDA event intervals are
summed over tiles; reported phase times are arithmetic means, excluding the
first call. Event creation/destruction, host pageable-memory staging, CPU
validation, synchronization and submission overhead are not isolated by CUDA
events. Event intervals may include stream scheduling gaps. Profile mode
adds instrumentation overhead; use session mode for baseline throughput.
Compare candidate caps using session mode first; profile the winners and
losers separately. No automatic choice or default change is made yet.

## User-reported session sweep, 2026-12-03
RTX 5060 Ti, 65536 records, five timed rounds, all completed runs verified
393216 digests each. Actual allocated tile and runtime versions were not
reported by the previous benchmark.

| Mode | Requested tile | Median ms | Median H/s |
|---|---:|---:|---:|
| oneshot | default 4096 | 293.523 | 223273.776 |
| session | 4096 | 311.180 | 210605.123 |
| session | 8192 | 187.244 | 350003.993 |
| session | 16384 | 338.820 | 193424.007 |
| session | 32768 | 361.207 | 181435.947 |
| session | 65536 | 380.838 | 172083.712 |

Session 8192 is the best observed candidate, not a confirmed universal
optimum. Equal-cap session was slower than contemporaneous one-shot.
The 4096-record session output was interrupted/incomplete, excluded.
Repeat in different candidate orders before changing defaults.

## Explicit block geometry and bounded tuner
Append BLOCK (0/32/64/128/256) after TILE in session or profile mode.
Default remains 32. The opt-in benchmark tune mode tests up to 24
tile/block combinations for the requested batch, using one warmup and
3..20 timed rounds per candidate. Batch is bounded to 65536. It verifies
all digests against the scalar reference, skips unsupported geometry and
allocation failures, aborts on unexpected runtime errors or mismatches.
It prints the fastest verified observed configuration, not a universal
optimum. No persistent cache or implicit default change.

    ./build-cuda/rinhash_bench cuda 65536 5 1 0 tune
    ./build-cuda/rinhash_bench cuda 65536 10 1 0 session 7168 64
    ./build-cuda/rinhash_bench cuda 65536 5 1 0 profile 7168 64

Repeat the selected configuration in a fresh process. Geometry and actual
tile size must be recorded, along with driver, GPU, and revision.

## User-reported profiling results (2026-12-03)
38 tests: 29 passed, 9 skipped, 0 failed, 3.60 s. Separate session test
passed in 0.39 s. Build emitted clock-skew warnings; exact checkout and
toolkit version not provided. RTX 5060 Ti, 36 SMs, 32 threads/block,
96 registers/thread, 3440 local bytes/thread, zero static shared bytes,
20 predicted resident blocks/SM, max 1536 threads/SM (41.67% predicted
occupancy). Local memory is not synonymous with spills.

| Actual tile | Kernel ms | H2D ms | D2H ms | Clear ms | Median H/s |
|---:|---:|---:|---:|---:|---:|
|4096|308.017|1.289|4.121|0.737|214117.460|
|8192|187.924|1.140|2.478|1.532|350641.709|
|16384|346.829|1.753|1.683|2.835|189066.490|
|32768|371.519|0.803|0.966|5.546|176407.862|
|65536|381.055|1.431|0.558|10.694|171505.239|

Uninstrumented session sweep, 65536 records, ten rounds:

| Actual tile | Median H/s |
|---:|---:|
|2048|151296.333|
|4096|215479.757|
|5120|280256.994|
|6144|340253.291|
|7168|364460.201|
|8192|351684.674|
|9216|323709.841|
|10240|283080.920|
|12288|237447.119|
|16384|190804.776|

Each uninstrumented candidate verified 720896 digests. Each profiled
candidate verified 393216. The kernel interval dominates the reported
event intervals; event and wall timings are not identical accounting.
No causal diagnosis of the nonlinear tile curve is established.

## User-reported launch tuning, 2026-12-03
RTX 5060 Ti, batch 65536, ten timed rounds plus warmup per candidate.
29 CTest passed, 9 skipped, zero failed (3.62 s). Clock-skew warnings
persisted. All 24 candidates completed the benchmark's digest checks.
Median H/s by actual tile and block:

| Tile | 32 | 64 | 128 | 256 |
|---:|---:|---:|---:|---:|
|2048|149906.257|151898.284|202343.207|157085.930|
|4096|213621.712|223607.526|235395.584|302273.511|
|6144|327101.489|323648.666|273536.817|372084.787|
|7168|354544.011|325453.130|309604.778|367437.764|
|8192|341306.735|351131.880|336272.164|357757.140|
|12288|227843.332|226600.887|245904.560|247534.914|

Best observed 372084.787 H/s, tile 6144/block 256. Fresh process
confirmation pending. No default change.

## Cooperative pipeline variants
Session/profile accept an optional WIDTH after BLOCK (1/4/8/16/32).
    ./build-cuda/rinhash_bench cuda 65536 10 1 0 session 6144 256 1
    ./build-cuda/rinhash_bench cuda 65536 10 1 0 session 6144 128 4
    ./build-cuda/rinhash_bench cuda 65536 5 1 0 profile 6144 128 8
Tune now explores up to 120 combinations (six tile caps, four block sizes,
five widths) and reports recommended_width as well as tile/block. It
rejects unsupported resource geometries, verifies all outputs and keeps
the existing default unchanged. Run with three rounds for an initial
sweep, then repeat winners with ten rounds in fresh processes.
Dynamic shared bytes are printed separately from static shared bytes.
No cooperative throughput measurements yet.

## User-reported cooperative provider measurements (2026-12-03)
RTX 5060 Ti, 65536 records, actual tile 6144/block 128.
29 tests passed, 9 skipped, zero failures, 4.20 s. Provider 19 eligible
geometries matched legacy vectors in normal/profile modes; width 4/block
256 was excluded. Clock-skew warnings persisted.

| Width | Session median H/s (10 rounds) | Profile kernel ms (5 rounds) | Best tune H/s (3 rounds) | Best tile/block |
|---:|---:|---:|---:|---|
|1|280012.916|231.521|391749.950|6144/256|
|4|85285.008|774.719|92595.105|7168/128|
|8|145662.392|457.576|148495.297|6144/128|
|16|522147.057|125.765|553183.169|12288/128|
|32|426128.065|151.700|448031.213|7168/32|

114 completed candidates, six unsupported (width 4/block 256);
29,884,416 verified digest comparisons across tuning including warmups.
Width 16 profile: H2D 2.327 ms, D2H 2.968 ms, clear 1.169 ms.
At block 128 the cooperative kernels report 100 registers and 2464 local
bytes per thread versus scalar-thread 96 and 3440; this does not establish
lower total local memory per hash. Best configuration needs independent
longer confirmation. The new shuffle16 experiment is stage-only, so
existing throughput commands still exercise the shared-memory variant.

## Shuffle16 and extended cooperative tile sweep
The user-reported stage-only test matched all 771 inputs plus tails for
shuffle16, and all five existing widths. CTest 29 passed, 9 skipped,
zero failures (5.75 s); verbose Argon2d 0.55 s. Clock-skew warnings remain.
The integrated variant has not yet been compiled or benchmarked.

Session/profile accept PERM after WIDTH: shared (default) or shuffle
(width 16 only).
    ./build-cuda/rinhash_bench cuda 65536 10 1 0 session 12288 128 16 shared
    ./build-cuda/rinhash_bench cuda 65536 10 1 0 session 12288 128 16 shuffle
    ./build-cuda/rinhash_bench cuda 65536 5 1 0 profile 12288 128 16 shuffle

Tune adds shuffle16 and extends shared16/shared32/shuffle16 tile caps
with 16384,24576,32768,49152,65536. Scalar/shared4/shared8 retain the
six original caps. Up to 204 candidates, subject to batch, available
memory and geometry constraints. Results include recommended_permutation.
    ./build-cuda/rinhash_bench cuda 65536 3 1 0 tune

Explicit tile allocation remains bounded by half reported free VRAM and
max_batch. Tile 65536 requests about 4.01 GiB of explicit device buffers,
not total peak VRAM. No automatic default change or persistent cache.

## User-reported shuffle16 integration results (2026-12-03)
RTX 5060 Ti, batch 65536, width16/block128, session median H/s:

| Tile | Shared16 | Shuffle16 |
|---:|---:|---:|
|12288|570158.928|492695.490|
|16384|558113.053|488563.254|
|24576|553206.750|486726.903|
|32768|597218.171|501350.742|
|49152|542263.335|482451.060|
|65536|565871.819|463028.932|

Five timed rounds each. Separate ten-round tile12288 runs: 546597.976
(shared), 490924.947 (shuffle). Profile mean kernel times 115.002 and
133.218 ms respectively; registers/thread 100 and 118, local bytes/thread
2464 both, predicted active blocks/SM 4 both. Shared dynamic bytes 8192
versus zero. The single best observation 597218.171 H/s is not sustained
throughput. The existing shuffle implementation duplicates G arithmetic
across four lanes; this is a plausible optimization opportunity, not a
measured attribution. CTest 29 passed, 9 skipped, zero failures (4.29 s),
23 eligible provider geometries matched 771 legacy vectors both ways.
New shuffle16_v2 and swizzle16 experiments are stage-only; no speed
claims until integrated and measured. Clock skew warnings persist.

## Second-generation variants
User-reported all eight Argon2d stages passed 771 inputs and tails; 29 CTest
passed, 9 skipped, zero failed (4.79 s); verbose stage 0.58 s.
Session/profile PERM now accepts shared, shuffle, shuffle_v2, swizzle.
Full tune covers up to 292 candidates; tune16 covers 176 (four width-16
variants, eleven tiles, four blocks). All results checked against CPU.
No default change. Integrated build and device validation pending.

    ./build-cuda/rinhash_bench cuda 65536 10 1 0 session 32768 128 16 shuffle_v2
    ./build-cuda/rinhash_bench cuda 65536 10 1 0 session 32768 128 16 swizzle
    ./build-cuda/rinhash_bench cuda 65536 3 1 0 tune16

## User-reported second-generation provider results (2026-12-03)
RTX 5060 Ti, batch 65536, tile 32768, block 128, width 16.
| Permutation | 10-round median H/s | 5-round mean kernel ms | Registers/thread | Best tune16 H/s | Tile/block |
|---|---:|---:|---:|---:|---|
| shared |627467.252|105.162|100|616194.302|32768/32|
| shuffle |545846.039|122.200|118|548602.217|32768/64|
| shuffle_v2 |451785.870|144.773|99|456053.254|32768/128|
| swizzle |624565.960|103.650|100|635767.977|49152/128|

All report local bytes/thread 2464 and four predicted active blocks/SM.
Shared/swizzle dynamic shared 8192 bytes, both shuffle variants zero.
176 tune16 candidates completed, 46,137,344 digest comparisons including
warmup. Best observation 635767.977 H/s (3 rounds), not sustained rate.
Shared and swizzle are effectively close in the controlled 10-round test;
no causal bank-conflict attribution without hardware counters.
29 CTest passed, 9 skipped, zero failures (5.46 s); 31 eligible provider
geometries matched 771 vectors in both normal/profile modes (47,802
comparisons), including all four block sizes for each new permutation.
Clock skew warnings persisted.
Direct16 and swizzle_direct16 are new stage-only experiments; performance
and compiled resource usage are not yet measured.

## Direct H-prime provider experiments
User-reported stage correctness: all ten variants matched 771 inputs
plus tails, 29 CTest passed, 9 skipped, zero failures (6.36 s).
Verbose Argon2d test 0.72 s. Clock skew warnings persisted.

Session/profile PERM additionally accepts direct and swizzle_direct
(width 16 only). Compare with shared and swizzle at identical geometry.
    ./build-cuda/rinhash_bench cuda 65536 10 1 0 session 49152 128 16 direct
    ./build-cuda/rinhash_bench cuda 65536 5 1 0 profile 49152 128 16 swizzle_direct

Full tune up to 380 candidates; tune16 up to 264; tunedirect only
shared16, swizzle16, direct16, swizzle_direct16 (176 candidates).
All timed and warmup digests verified against CPU. Candidate output
includes compiled resource attributes and estimated dynamic shared size.
    ./build-cuda/rinhash_bench cuda 65536 3 1 0 tunedirect
No automatic default change. Direct provider builds and measurements
remain unverified.
