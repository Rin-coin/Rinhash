# Batch API

The public C ABI supports packed arrays of 80-byte input records and 32-byte output records. The caller supplies count and byte capacities. Count zero is a successful no-op for supported backends. Overlapping buffers, insufficient capacities, null nonempty buffers, and count multiplication overflow are rejected. The implementation stages results before committing output, so errors leave output unchanged. The caller must provide valid allocated buffers of the stated sizes.

AUTO selects SSE2 when compiled and supported, otherwise CPU_SCALAR. Explicit unavailable backends return RINHASH_UNSUPPORTED_BACKEND; no silent CPU fallback is allowed. SSE2 accelerates the fixed-length BLAKE3 stage only; GPU backends remain unavailable. The original batch API remains sequential; temporary storage is 32 bytes per record plus cryptographic workspace. Split very large workloads into bounded batches. Backend IDs are reserved for future implementations, not a promise of device availability.

The existing single-hash ABI and v1 digest algorithm are unchanged. Device selection and async execution are future work.

## Parallel CPU batches

rinhash_compute_batch_parallel accepts an explicit worker limit from 1 to 256. OpenMP is optional and detected at build time; set RINHASH_ENABLE_OPENMP=OFF for a serial-only build. Query rinhash_cpu_parallel_available before requesting multiple workers. Unsupported parallel requests fail without modifying output. The runtime can schedule fewer threads than requested. Each worker hashes separate records and writes disjoint staging regions; output is published only after all workers succeed. No global thread settings are changed. Parallel batches use the selected CPU backend. The OpenMP runtime controls worker creation; the API cannot recover from runtime process termination on resource exhaustion. Each worker requires its own cryptographic workspace.

## CPU capabilities

rinhash_cpu_features reports CPU/OS usable instruction sets, not implemented backends. x86 AVX2 and AVX-512F require CPUID and OSXSAVE/XCR0 support. AVX-512F alone is not sufficient for kernels requiring other AVX-512 extensions; those must add their own checks. ARM32 detection is conservative on unsupported platforms; AArch64 assumes its supported user-space ABI. rinhash_cpu_preferred_backend returns SSE2 when available, otherwise scalar. Batch execution resolves AUTO once and invokes the selected kernel. The single-hash reference API remains unchanged. 
