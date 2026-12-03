# Native Argon2d foundation

The new internal primitives implement unkeyed BLAKE2b (RFC 7693) and H-prime (RFC 9106 section 3.3), with explicit little-endian encoding and variable digest sizes. They are not yet used by the production hash path. The existing libargon2 reference and workspace callbacks are unchanged.

Next: fixed v1 parameter initialization H0, 1024-byte initial blocks, BlaMka permutation, Argon2d reference indexing, second-pass XOR, finalization, and independent comparison against libargon2 before enabling native execution. No speedup or dependency removal is claimed yet.

BLAKE2b tests include published empty and abc digests; H-prime tests exercise boundary output sizes and composition. Independent H-prime known-answer vectors and full execution remain pending.
