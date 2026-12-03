# Legacy compatibility vectors

The pinned Go oracle generates 771 vectors: zero, all-ones, sequential bytes, 640 single-bit inputs and 128 deterministic pseudorandom inputs.

The generated vectors are committed at `tests/consensus_vectors/v1-vectors.txt`
(771 lines, SHA-256 087fd9a506537ae6cd2448730ff097a0172f5a55483d23e45e8c19cbf2306b2a).
They were generated on 2026-12-03, independently recomputed in full with an
independent Python implementation (771/771 matched), and the C compatibility
suite passes against them on Linux — see `docs/roadmap.md` (Progress log).

Run the suite against the committed vectors:

    cmake -S . -B build -DBUILD_TESTING=ON -DRINHASH_VECTOR_FILE=tests/consensus_vectors/v1-vectors.txt
    cmake --build build
    ctest --test-dir build --output-on-failure

Regenerate the vectors (requires Go and git; the generator checks out the
pinned legacy revision and verifies it):

    python3 tests/consensus_vectors/generate.py tests/consensus_vectors/v1-vectors.txt

Use --checkout /path/to/legacy for a local clone with cached Go dependencies. The committed vectors are enabled by default in new builds; an explicitly empty RINHASH_VECTOR_FILE disables the suite. A missing or invalid supplied file fails the test. API smoke tests alone do not establish consensus compatibility.
