# Milestone 5: Expiry and Hardening

**Goal:** Add Redis-style active random-sampling expiry sweeps, enforce all resource limits, implement signal-safe graceful shutdown (`SIGINT`/`SIGTERM`), and verify clean ASan + UBSan runs.  
**Reference:** [DESIGN.md](../DESIGN.md) Sections 2.2, 4.2, 4.7, 6, 7, and 9.

---

## Checkpoint 5.1: Active random-sampling expiry sweep in `Store`

**What to build:**
1. Alongside the main hash map in `Store`, maintain a dense `std::vector<std::string>` of keys that currently have a TTL, and store each key's index in its map `Entry` (`std::optional<std::size_t> ttlIndex`).
2. Keep insertions and removals `O(1)` using swap-with-last (updating the swapped element's `ttlIndex` in the map!).
   - Add to the TTL list on `Expire` (if not already present).
   - Remove from the TTL list on `Del`, `Set` without TTL, lazy expiry, and active sweep.
3. Inject a random source (for example a `std::mt19937_64` seed or RNG interface) so tests are deterministic.
4. Implement `std::size_t Sweep(std::size_t sampleSize = 20, std::size_t maxRounds = 16)`:
   - Each round: Sample up to `sampleSize` keys, erase expired ones, count `expired`.
   - Stop early if `expired * 4 <= sampled` (<= 25% expired) or `maxRounds` is reached.

**Performance focus:** Bounded rounds guarantee a sweep tick can never stall the single-threaded event loop even if millions of keys expire at once.

**Verify (`tests/store_test.cpp` with `FakeClock` + seeded RNG):**
- [ ] `ttlIndex` invariants stay valid after interleaved `Set`, `Expire`, `Del`, and `Sweep` calls.
- [ ] `Sweep` stops after 1 round when <= 25% of sampled keys are expired, and continues up to `maxRounds` when > 25% are expired.
- [ ] Expired keys are physically removed from both the main map and the TTL list.

---

## Checkpoint 5.2: Periodic sweep timer in `EventLoop`

**What to build:**
1. Track `nextSweepTime = now + 100ms` in `EventLoop`.
2. Compute `poll()`'s timeout dynamically as `max(0, nextSweepTime - now)` so idle servers wake up on schedule without busy-waiting.
3. When `now >= nextSweepTime`, call `store.Sweep()` and advance `nextSweepTime`.

**Verify:**
- [ ] End-to-end test with a short real TTL (for example 1 second) confirms expired keys are reclaimed even when no client accesses them.

---

## Checkpoint 5.3: Signal-safe graceful shutdown (`SIGINT`, `SIGTERM`)

**What to build:**
1. Create a non-blocking self-pipe (`::pipe()` + `O_NONBLOCK` on both ends) monitored in `EventLoop`'s `poll()` set.
2. Install `SIGINT` and `SIGTERM` handlers via `::sigaction` (without `SA_RESTART`) that **only** set a `volatile std::sig_atomic_t` flag and write 1 byte to the self-pipe's write end (`::write` is async-signal-safe; ignore `EAGAIN`).
3. When `poll()` wakes on the self-pipe (or `EINTR` with the flag set), `EventLoop` exits cleanly, closes all client connections and the listener via RAII, logs shutdown, and `main()` returns `EXIT_SUCCESS`.

**Security & correctness focus:** The self-pipe eliminates the classic signal-before-`poll()` race condition without calling any non-async-signal-safe functions inside the handler.

**Verify:**
- [ ] Send `SIGINT` (`Ctrl+C`) and `SIGTERM` (`kill -TERM <pid>`) while idle and while clients are connected; confirm clean shutdown log and exit code `0`.

---

## Checkpoint 5.4: Hostile-input audit and ASan/UBSan verification

**What to build:**
1. Add a `sanitizers` preset in `CMakePresets.json` enabling `-fsanitize=address,undefined -fno-omit-frame-pointer`.
2. Audit and test every hard limit from [DESIGN.md](../DESIGN.md) Section 2.2:
   - Max bulk string size (1–8 MB), max arguments per command (~1024), max input buffer per client, max output buffer per client (~16 MB).
   - Rapid connect/disconnect storms, invalid UTF-8/binary payloads, oversized headers, and zero-length frames.
3. *(Optional)* Add a `coverage` preset using `--coverage` with `gcov-16` / `gcovr` to inspect branch coverage on `Rediy_core`.

**Verify:**
- [ ] `cmake --preset sanitizers && cmake --build --preset sanitizers && ctest --preset sanitizers` passes with zero ASan/UBSan findings.
- [ ] Confirm `EMFILE` / connection-limit behavior does not crash or spin-loop.
