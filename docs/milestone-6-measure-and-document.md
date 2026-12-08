# Milestone 6: Measure and Document

**Goal:** Benchmark Rediy honestly with `redis-benchmark`, identify any real hot spots from measurements, and finalize user-facing documentation.  
**Reference:** [DESIGN.md](../DESIGN.md) Sections 2.2, 7, and 9.

---

## Checkpoint 6.1: Release build and `redis-benchmark` measurements

**Why this checkpoint:** Debug builds and isolated unit tests cannot establish
real throughput or latency. Release measurements show how the complete system
behaves, but only when workload, compiler, machine, pipelining, and logging
conditions are recorded. Optimize only after evidence identifies a bottleneck.

**What to build / run:**
1. Build the `release` preset (`cmake --preset release && cmake --build --preset release`).
2. Start `./build/release/bin/Rediy` (with debug logging disabled or minimal logging so stdout I/O doesn't dominate measurements).
3. Run `redis-benchmark` against port `5123` for the supported commands, both without pipelining (`-P 1`) and with pipelining (`-P 16`):
   - `redis-benchmark -p 5123 -t ping,set,get -n 100000 -c 50 -P 1`
   - `redis-benchmark -p 5123 -t ping,set,get -n 100000 -c 50 -P 16`
4. Record throughput (requests/sec), p50/p99 latency, compiler version, OS/CPU, and exact command flags.

**Performance focus:** Measure before optimizing. If numbers reveal a bottleneck (for example per-command allocations, log overhead, or stateless parser re-scans on large buffers), note it clearly with evidence rather than guessing.

**Verify:**
- [ ] Benchmark runs complete with zero errors or dropped connections.
- [ ] Release build remains stable across repeated benchmark runs.

---

## Checkpoint 6.2: Finalize `README.md` and document Redis deviations

**Why this checkpoint:** A learning implementation is useful only if another
person can reproduce its build, understand its guarantees, and distinguish it
from Redis. Explicit deviations prevent temporary learning constraints from
being mistaken for production compatibility or correctness.

**What to update:**
1. Update [README.md](../README.md) status from Milestone 0 scaffold to the completed MVP.
2. Document:
   - Build, test, and run instructions (including `--port` and sanitizer presets).
   - Supported commands and exact behavior (`PING`, `ECHO`, `SET`, `GET`, `DEL`, `EXISTS`, `EXPIRE`, `TTL`).
   - Known deviations from Redis (for example no inline commands, no persistence/auth/TLS/transactions, single-threaded `poll()` instead of `kqueue`/`epoll`, supported `SET` subset).
   - Recorded `redis-benchmark` numbers and machine details, plus observed hot spots and candidate follow-ups (such as `kqueue`/`epoll`, resumable parser, or `SET` options `EX`/`PX`/`NX`/`XX`).

**Verify:**
- [ ] Follow your own `README.md` instructions from a clean build directory and confirm every command works as written.
- [ ] All CI checks (`unit-tests` and sanitizers if added) pass on `main`.
