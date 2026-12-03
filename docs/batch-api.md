# Batch API

The public C ABI supports packed arrays of 80-byte input records and 32-byte output records. The caller supplies count and byte capacities. Count zero is a successful no-op for supported backends. Overlapping buffers, insufficient capacities, null nonempty buffers, and count multiplication overflow are rejected. The implementation stages results before committing output, so errors leave output unchanged. The caller must provide valid allocated buffers of the stated sizes.

AUTO currently selects CPU_SCALAR. Explicit unavailable backends return RINHASH_UNSUPPORTED_BACKEND; no silent CPU fallback is allowed. No GPU or SIMD backend is implemented by this change. Scalar batching is sequential; temporary storage is 32 bytes per record plus cryptographic workspace. Split very large workloads into bounded batches. Backend IDs are reserved for future implementations, not a promise of device availability.

The existing single-hash ABI and v1 digest algorithm are unchanged. Device selection, async execution and parallel workers are future work.
