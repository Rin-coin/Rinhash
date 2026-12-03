# RinHash v1
Compatibility source: https://github.com/Rin-coin/go-rinhash/blob/cafd6281782aae271279a7d8be257ecb1f5c5bde/rinhash/rinhash.go

Input: exactly 80 bytes, serialized by the caller. BLAKE3 unkeyed digest (32 bytes); Argon2d version 0x13 using the digest as password, ASCII salt RinCoinSalt (11 bytes excluding NUL), time cost 2, memory 64 KiB, parallelism 1, output 32 bytes, no secret or associated data; SHA3-256 of that output. Return raw bytes, without reversal or numeric target policy.

The legacy CUDA kernel does not copy its final digest to its output buffer; do not use it as the reference. CPU/GPU equality and ASIC resistance are not established.
