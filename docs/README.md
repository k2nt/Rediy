# Rediy Milestone Guides

Step-by-step learning and exercise guides for every milestone in [DESIGN.md](../DESIGN.md). Each milestone is broken into small, verifiable checkpoints.

| # | Guide | Focus | Done when |
|---|---|---|---|
| 0 | [Milestone 0: Project setup](./milestone-0-project-setup.md) | CMake presets, warnings, GoogleTest, C++23 check | Empty server builds; smoke test passes |
| 1 | [Milestone 1: Client-server connection](./milestone-1-client-server-connection.md) | `UniqueFd`, blocking TCP server, signal/error handling, unit tests | `redis-cli -p 5123 PING` returns `PONG` |
| 2 | [Milestone 2: RESP protocol](./milestone-2-resp-protocol.md) | `Rediy_core`, RESP2 encoder, incremental parser, `PING`/`ECHO` | `redis-cli` `PING` and `ECHO hi` work; parser/encoder tests pass |
| 3 | [Milestone 3: Commands and store](./milestone-3-commands-and-store.md) | In-memory store, injectable clock, lazy expiry, dispatcher, MVP commands | `redis-cli` runs all MVP commands; fake-clock unit tests pass |
| 4 | [Milestone 4: Many clients, one thread](./milestone-4-many-clients-one-thread.md) | Non-blocking sockets, `Connection`, `poll()` event loop, backpressure | Pipelining, 100 parallel clients, and slow-reader tests pass |
| 5 | [Milestone 5: Expiry and hardening](./milestone-5-expiry-and-hardening.md) | Active random-sampling expiry sweep, hard limits, graceful shutdown, sanitizers | Sweep, limits, clean shutdown, and ASan/UBSan runs pass |
| 6 | [Milestone 6: Measure and document](./milestone-6-measure-and-document.md) | `redis-benchmark`, hotspot notes, README and Redis deviation docs | Benchmarks recorded and README finalized |

## Working rule

- **Socket-free core:** Keep `src/resp/`, `src/store/`, and `src/commands/` completely free of POSIX/socket headers so they stay fast and easy to unit-test.
- **Verify each checkpoint:** Build cleanly with zero warnings (`-Wall -Wextra -Wpedantic -Wconversion -Wshadow`) and run `ctest --preset debug` before moving to the next checkpoint.
