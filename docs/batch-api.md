# Batch API

The public C ABI supports packed arrays of 80-byte input records and 32-byte output records. The caller supplies count and byte capacities. Count zero is a successful no-op for supported backends. Overlapping buffers, insufficient capacities, null nonempty buffers, and count multiplication overflow are rejected. The implementation stages results before committing output, so errors leave output unchanged. The caller must provide valid allocated buffers of the stated sizes.

AUTO selects AVX-512, then AVX2, then SSE2, then NEON, then CPU_SCALAR according to build and CPU/OS support. Explicit unavailable backends return RINHASH_UNSUPPORTED_BACKEND; no silent CPU fallback is allowed. SSE2, AVX2, AVX-512 and NEON accelerate the fixed-length BLAKE3 stage only; GPU backends remain unavailable. The original batch API remains sequential; temporary storage is 32 bytes per record plus cryptographic workspace. Split very large workloads into bounded batches. Backend IDs are reserved for future implementations, not a promise of device availability.

The existing single-hash ABI and v1 digest algorithm are unchanged. Device selection and async execution are future work.

## Parallel CPU batches

rinhash_compute_batch_parallel accepts an explicit worker limit from 1 to 256. OpenMP is optional and detected at build time; set RINHASH_ENABLE_OPENMP=OFF for a serial-only build. Query rinhash_cpu_parallel_available before requesting multiple workers. Unsupported parallel requests fail without modifying output. The runtime can schedule fewer threads than requested. Each worker hashes separate records and writes disjoint staging regions; output is published only after all workers succeed. No global thread settings are changed. Parallel batches use the selected CPU backend. The OpenMP runtime controls worker creation; the API cannot recover from runtime process termination on resource exhaustion. Each worker requires its own cryptographic workspace.

## CPU capabilities

rinhash_cpu_features reports CPU/OS usable instruction sets, not implemented backends. x86 AVX2 and AVX-512F require CPUID and OSXSAVE/XCR0 support. AVX-512F alone is not sufficient for kernels requiring other AVX-512 extensions; those must add their own checks. ARM32 detection is conservative on unsupported platforms; AArch64 assumes its supported user-space ABI. rinhash_cpu_preferred_backend returns AVX-512 when available, then AVX2, SSE2, NEON, and scalar. Batch execution resolves AUTO once and invokes the selected kernel. The single-hash reference API remains unchanged. 

AVX2 groups up to eight records in parallel BLAKE3 lanes; tails use zero-filled inactive lanes. OpenMP schedules groups independently. Argon2d and SHA3 remain per-record dependency calls. MSVC AVX2 builds are not enabled yet. No end-to-end speedup is asserted before benchmarking.

AVX-512F groups up to sixteen records, using zero-filled inactive lanes and native rotates. Argon2d and SHA3 remain unchanged. AUTO preference is capability-based, not a measured throughput ranking. The new kernel requires validation before production use.

NEON groups up to four records on supported AArch64 GNU-style compiler builds. Explicit NEON requests fail if the backend was not compiled or the CPU/OS capability is unavailable. The ARM32 and MSVC ARM64 builds remain pending; no performance or compatibility claim is made before testing.

## Argon2d workspace lifetime

Each CPU batch worker opens a thread-local workspace scope. libargon2 allocation callbacks retain its scratch allocation between records and release it when the worker leaves the batch. Nested scopes restore the previous scope. The single-hash reference path outside a scope still calls argon2_hash. Each active worker uses approximately 64 KiB of Argon2d scratch plus other stage state; memory is not retained across batches. The dependency's normal memory clearing remains enabled. Allocation or crypto errors prevent staged output publication. This is an allocation optimization, not a replacement for native Argon2d or a measured speedup.

When native Argon2d is opted in, each CPU batch kernel passes its selected backend into Argon2d. Matching opt-in SIMD permutations are used if available, otherwise native scalar is used. The single-hash API uses native scalar in native mode. Default libargon2 retains its own internal implementation selection. No change to the digest or public ABI.

## GPU device API
Explicit GPU requests now route through the common provider layer; device 0 is selected by the existing batch API, or use rinhash_compute_batch_gpu for an explicit index. AUTO remains CPU-only. GPU execution requires workers=1. No GPU provider is implemented yet; all GPU requests remain unsupported. See gpu-backend.md for the provider contract and device enumeration.

The experimental CUDA provider is now available in source with RINHASH_ENABLE_CUDA=ON; earlier statements that all GPU backends are unimplemented describe the prior stage. Other GPU providers remain unsupported. AUTO remains CPU-only. CUDA device discovery does not imply that the experimental kernel has been verified on that device.
