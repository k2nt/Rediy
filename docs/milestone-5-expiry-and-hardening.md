# Milestone 5: Expiry and Hardening

**Goal:** Add Redis-style active random-sampling expiry sweeps, enforce all resource limits, implement signal-safe graceful shutdown (`SIGINT`/`SIGTERM`), and verify clean ASan + UBSan runs.  
**Reference:** [DESIGN.md](../DESIGN.md) Sections 2.2, 4.2, 4.7, 6, 7, and 9.

---

## Checkpoint 5.1: Active random-sampling expiry sweep in `Store`

**Why this checkpoint:** Lazy expiry keeps expired keys invisible only when
accessed; unused expired values could otherwise occupy memory forever. A
random-sampling active sweep reclaims them with bounded work, while the dense
TTL-key index avoids scanning every store entry on each timer tick.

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

**Why this checkpoint:** The store can perform a bounded sweep, but something
must invoke it even while no client is active. A deadline-based `poll()`
timeout supplies timer-like behavior without a separate thread or a busy loop.

**What to build:**
1. Track `nextSweepTime = now + 100ms` in `EventLoop`.
2. Compute `poll()`'s timeout dynamically as `max(0, nextSweepTime - now)` so idle servers wake up on schedule without busy-waiting.
3. When `now >= nextSweepTime`, call `store.Sweep()` and advance `nextSweepTime`.

**Verify:**
- [ ] End-to-end test with a short real TTL (for example 1 second) confirms expired keys are reclaimed even when no client accesses them.

---

## Checkpoint 5.3: Signal-safe graceful shutdown (`SIGINT`, `SIGTERM`)

**Why this checkpoint:** A signal handler runs asynchronously and can interrupt
almost any operation. Only a very small set of C and POSIX functions is safe
inside one, so the handler records intent and wakes the normal event-loop
thread to perform logging and cleanup.

**What to build:**
1. Create a non-blocking self-pipe (`::pipe()` + `O_NONBLOCK` on both ends) monitored in `EventLoop`'s `poll()` set.
2. Install `SIGINT` and `SIGTERM` handlers via `::sigaction` (without `SA_RESTART`) that **only** set a `volatile std::sig_atomic_t` flag and write 1 byte to the self-pipe's write end (`::write` is async-signal-safe; ignore `EAGAIN`).
3. When `poll()` wakes on the self-pipe (or `EINTR` with the flag set), `EventLoop` exits cleanly, closes all client connections and the listener via RAII, logs shutdown, and `main()` returns `EXIT_SUCCESS`.

**Security & correctness focus:** The self-pipe eliminates the classic signal-before-`poll()` race condition without calling any non-async-signal-safe functions inside the handler.

**Verify:**
- [ ] Send `SIGINT` (`Ctrl+C`) and `SIGTERM` (`kill -TERM <pid>`) while idle and while clients are connected; confirm clean shutdown log and exit code `0`.

---

## Checkpoint 5.4: Hostile-input audit and ASan/UBSan verification

**Why this checkpoint:** Unit tests cover expected behavior; hostile tests
challenge parser bounds, allocation behavior, and cleanup under invalid input.
ASan and UBSan add runtime checks for memory and undefined-behavior bugs that
ordinary test assertions may not observe.

**What to build:**
1. Add a `sanitizers` preset in `CMakePresets.json` enabling `-fsanitize=address,undefined -fno-omit-frame-pointer`.
2. Audit and test every hard limit from [DESIGN.md](../DESIGN.md) Section 2.2:
   - Max bulk string size (1–8 MB), max arguments per command (~1024), max input buffer per client, max output buffer per client (~16 MB).
   - Rapid connect/disconnect storms, invalid UTF-8/binary payloads, oversized headers, and zero-length frames.
3. *(Optional)* Add a `coverage` preset using `--coverage` with `gcov-16` / `gcovr` to inspect branch coverage on `Rediy_core`.

**Verify:**
- [ ] `cmake --preset sanitizers && cmake --build --preset sanitizers && ctest --preset sanitizers` passes with zero ASan/UBSan findings.
- [ ] Confirm `EMFILE` / connection-limit behavior does not crash or spin-loop.
