# Legacy compatibility vectors

The pinned Go oracle generates 771 vectors: zero, all-ones, sequential bytes, 640 single-bit inputs and 128 deterministic pseudorandom inputs.

    python3 tests/consensus_vectors/generate.py build/v1-vectors.txt
    cmake -S . -B build -DBUILD_TESTING=ON -DRINHASH_VECTOR_FILE=build/v1-vectors.txt
    cmake --build build
    ctest --test-dir build --output-on-failure

Use --checkout /path/to/legacy for a local clone with cached Go dependencies. The vector file is not yet generated or committed. The suite is opt-in; a missing or invalid supplied file fails the test. API smoke tests alone do not establish consensus compatibility.
