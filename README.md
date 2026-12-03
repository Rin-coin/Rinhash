# RinHash
MIT-licensed portable proof-of-work hashing library. Initial CPU reference integration; SIMD and GPU backends are pending.

Install CMake 3.20+, a C compiler, OpenSSL 3 and libargon2 development packages.
```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
BLAKE3 is fetched from upstream, or supplied via FETCHCONTENT_SOURCE_DIR_BLAKE3. The API accepts exactly 80 serialized bytes and returns 32 raw bytes. Do not deploy in consensus before independent vectors and cross-platform verification pass.
