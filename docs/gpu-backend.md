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
