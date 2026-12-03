# GPU provider contract

Public device enumeration and explicit-device synchronous batch APIs use backend-local device indices. Indices are not stable identifiers across driver or hardware changes. Uncompiled providers return unsupported; a compiled provider may report zero usable devices. Query failures leave caller output unchanged. The existing batch API selects GPU device 0 only for explicit GPU requests; AUTO remains CPU-only. GPU requests with CPU worker counts other than one return unsupported.

Providers register at compile time through the internal C ABI in src/gpu/backend.h. No global mutable registry or CPU fallback exists. Providers must implement all three cryptographic stages on-device, check runtime errors including synchronization, handle bounded device allocations and release resources before returning. Output is staged on the host and published only on complete success. Runtime errors use RINHASH_DEVICE_ERROR (appended status value 6), allocation failures use RINHASH_OUT_OF_MEMORY. Providers must preserve the calling thread's current device where applicable. All existing enum values and public signatures remain unchanged.

Initial CUDA design: device kernels for fixed BLAKE3, fixed Argon2d (64 KiB per independent input, two passes, one lane), and fixed SHA3-256. Tile batches to available memory; preserve input order. Start with correctness-first kernels and compare all 771 legacy vectors on real devices before optimizing memory layout, warp cooperation or asynchronous transfers. Do not advertise availability until an actual implementation is compiled and usable.

No GPU provider is registered by this commit. The synthetic test provider exercises common validation, staging and partial failure handling only; it cannot be selected through the public API. Test execution pending.

## CUDA stage implementation
The fixed 80-byte BLAKE3 device primitive and stage-only test launcher are implemented under src/gpu/cuda. RINHASH_ENABLE_CUDA_STAGES is opt-in and does not make the public CUDA provider available. One thread computes one input; launch tails are guarded. The test suite includes 4096 CPU/GPU comparisons and optional upstream-oracle comparisons. CUDA compilation and device execution are pending.

CUDA BLAKE2b and H-prime device primitives are now available for the upcoming Argon2d kernel. The device-only helpers share no CPU provider dependency. Their bounded stage-only launcher and CPU differential test are included in RINHASH_ENABLE_CUDA_STAGES. No public CUDA provider is registered yet.

CUDA Argon2d now has a correctness-first device implementation: one thread per input, 64 KiB global scratch per record, fixed version 0x13, two passes, one lane. Stage-only launcher reuses a maximum 256-record scratch tile (16 MiB), checks runtime errors and stages output until complete success. Optional libargon2 and native CPU comparisons cover 771 stage inputs. No public provider registered; compilation and real-device execution pending.

CUDA fixed 32-byte SHA3-256 completes the three device-stage source implementations. Keccak-f[1600] uses 24 rounds and FIPS 202 SHA3 padding. The stage-only test covers 4096 inputs against CPU native and optional OpenSSL, launch tails and exact host in-place operation. Full device pipeline and provider registration remain pending; no CUDA execution results are claimed.

## Experimental full CUDA provider
RINHASH_ENABLE_CUDA=ON registers the CUDA provider, separately from stage-only tests. The fused kernel performs BLAKE3, Argon2d and SHA3-256 in one device thread per input, with no host cryptographic computation. Device indices are CUDA runtime ordinals. Each synchronous request uses a private nonblocking stream and restores the calling thread's previous device. Tile capacity is bounded by 4096 records and half reported free device memory divided by 65648 bytes per record (64 KiB scratch plus packed input/output). The allocation may still fail because runtime overhead or other allocations are not reserved; failures propagate with caller output unchanged. Scratch clearing is attempted before cleanup. Device count reports runtime discovery, not proof of kernel compatibility or consensus verification. The provider remains experimental and off by default. Full-vector tests cover every enumerated device, the legacy batch API, invalid devices, overlap and capacity checks. CUDA compilation and real hardware execution are pending.

## Validation update
User-reported RTX 5060 Ti SM 120 tests passed all five CUDA tests on 2026-12-03, including 771 legacy vectors. See roadmap.md for scope. The provider remains opt-in and experimental; no throughput or broader hardware compatibility is established.

## Reusable sessions (experimental)
The optional rinhash_gpu_session_create/compute/destroy API retains a CUDA
stream, device scratch and I/O allocations, plus common host staging bounded
by max_batch. Tile limit 0 means 4096, explicit limits 1..65536; the actual
tile is further bounded by half reported free memory and max_batch. Other
providers reject sessions until implemented. Existing one-shot calls are
unchanged. Callers serialize access and destruction per handle; no shared
global cache or implicit session. Compute preserves output on failure, and
runtime failure poisons the session. Destroy consumes the handle even if
device cleanup fails; a failed runtime/device selection may prevent resource
release or wiping. Scratch is cleared per request, and device restoration is
attempted after every call. Input/output buffers remain allocated until
destroy; this API is intended for public hash inputs, not secret storage.
Implementation not yet built or executed. See benchmarks/README.md.

The session resource snapshot and opt-in profiled compute APIs expose actual
tile capacity, explicit allocation bytes, CUDA function attributes and
occupancy prediction, plus event intervals for transfers, fused kernel and
scratch clear. The normal compute path remains uninstrumented. Profiling
uses per-request events and preserves atomic output/error handling.
Neither event timing nor static resource attributes constitute measured
peak VRAM or achieved occupancy. Implementation validation pending.

Session create_ex accepts explicit CUDA threads-per-block 32, 64, 128 or
256 (zero means 32); geometry must fit the compiled kernel and predicted
resident block count must be nonzero. Both normal and profiled launches
use the selected geometry. Existing create and one-shot defaults remain
unchanged. The optional benchmark tuner recommends a measured configuration
without automatically changing library defaults or persisting a cache.

Experimental create_variant adds width 1/4/8/16/32 (CUDA threads per
hash). Width 1 is the existing kernel; cooperative widths use a
private 1024-byte dynamic shared block per group. BLAKE3, initialization,
final H-prime and SHA3 run on the group leader. The logical Argon2
parameters and global scratch size per hash are unchanged. Unsupported
dynamic shared-memory/occupancy geometry is rejected. No opt-in shared
memory carveout is requested. Existing constructors and one-shot defaults
remain width 1. The existing resource struct is ABI-unchanged; static
shared bytes exclude dynamic shared bytes, which can be derived from
block size and width. Provider integration is not yet device-validated.

The experimental create_kernel constructor selects SHARED (existing
width variants, including scalar width 1) or SHUFFLE16 (width 16 only).
SHUFFLE16 uses no dynamic permutation shared memory. Both run the same
consensus parameters and allocate identical global scratch per hash.
All older constructors and resource structure layouts remain unchanged.
Resource queries refer to the selected kernel; normal/profile launches
use identical geometry. Unsupported combinations are rejected, not silently
substituted. Provider integration awaits real-device validation.

SHUFFLE16_V2 (2) and SWIZZLE16 (3) are explicit width-16 variants.
V2 has zero dynamic permutation shared bytes; swizzle uses the shared
allocation size. Existing enum values, defaults and struct layouts remain.
Integrated kernels await device validation. No fallback.

DIRECT16 (4) and SWIZZLE_DIRECT16 (5) require width 16, use the
corresponding shared permutation and direct H-prime scratch I/O.
They allocate the same global scratch and dynamic shared memory as
their respective baseline. Existing enum values and constructors are
unchanged. Integrated kernel compilation and device execution pending;
no claim about actual local memory or throughput improvement.
