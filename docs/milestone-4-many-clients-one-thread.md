# Milestone 4: Many Clients, One Thread

**Goal:** Replace Milestone 1's blocking single-client loop with a single-threaded, non-blocking `poll()` event loop and per-client `Connection` state with bounded buffers and backpressure.  
**Reference:** [DESIGN.md](../DESIGN.md) Sections 2.2, 4.6, 4.7, 5, 7, and 9.

---

## Checkpoint 4.1: Non-blocking socket helper and platform header

**Why this checkpoint:** `accept()`, `recv()`, and `send()` must no longer stop
the single thread while an operation waits for the peer. They will instead
return `EAGAIN`/`EWOULDBLOCK`, which means “retry after readiness is reported.”
Platform differences are isolated in one helper layer rather than spread
through server logic.

**What to build:**
1. Create a small platform/socket helper header (`src/net/platform.h` or similar) isolating macOS vs. Linux differences:
   - Setting `O_NONBLOCK` via `::fcntl(fd, F_GETFL)` / `F_SETFL`.
   - Suppressing `SIGPIPE` (`MSG_NOSIGNAL` on Linux; `SO_NOSIGPIPE` on macOS, plus keeping `SIGPIPE` ignored).
2. Update `TcpServer::acceptConnection()` to treat `EAGAIN` / `EWOULDBLOCK` as the normal end of a non-blocking `::accept()` drain loop.
3. Add a `BoundPort()` helper using `::getsockname()` so tests can bind to `127.0.0.1:0` and discover the ephemeral port.

**Verify:**
- [ ] Unit test verifies the non-blocking accept loop stops normally when the accept queue is drained.
- [ ] Unit test verifies binding to port `0` exposes a non-zero `BoundPort()`.

---

## Checkpoint 4.2: Per-client `Connection` state machine

**Why this checkpoint:** Once I/O is non-blocking, one call may read or write
only part of a protocol exchange. Each connection therefore needs persistent
input/output state and a bounded amount of pending work. The buffers are part
of the resource budget, not merely convenience storage.

**What to build:**
1. Create `src/net/connection.h` and `src/net/connection.cpp`.
2. Each `Connection` owns:
   - `Net::UniqueFd m_socket` (non-blocking).
   - `std::string m_inputBuffer` (bounded by configurable max input size).
   - `std::string m_outputBuffer` + `std::size_t m_outputOffset` (drain offset; compact/clear when drained, bounded by ~16 MB cap).
   - `bool m_closeAfterFlush` (used when sending a protocol error before closing).
3. Implement non-blocking `OnReadable(...)` and `OnWritable()`:
   - **Read path:** Loop `::recv()` until `EAGAIN`/`EWOULDBLOCK`, append to `m_inputBuffer`, run parse → dispatch → encode until parser needs more bytes, erase consumed input prefix once per batch.
   - **Write path:** Try writing immediately from `m_outputBuffer` starting at `m_outputOffset`; if partial or `EAGAIN`, keep remaining bytes and ask the event loop for `POLLOUT`.
   - **Backpressure:** If `m_outputBuffer` exceeds its cap, stop reading from that client (or mark it for close so a slow reader cannot OOM the server).

**Performance & security focus:**
- Tracking `m_outputOffset` avoids `O(N)` `erase(0, sent)` on every partial write; reset `m_outputBuffer.clear(); m_outputOffset = 0;` once fully drained.
- Hard caps on both input and output buffers prevent a single malicious or stalled client from exhausting memory.

**Verify:**
- [ ] Unit/loopback test using `::socketpair(AF_UNIX, SOCK_STREAM, 0, fds)` verifies partial reads, pipelined commands, partial writes, and `m_closeAfterFlush` on protocol errors.

---

## Checkpoint 4.3: Single-threaded `poll()` event loop

**Why this checkpoint:** `poll()` multiplexes many descriptors without one
thread per client. A single thread simplifies store synchronization and command
execution, but the event loop must never perform an unbounded operation:
One stalled client must not block every other client.

**What to build:**
1. Create `src/net/event_loop.h` and `src/net/event_loop.cpp` (replacing `TcpServer`'s blocking `for (;;)` loop).
2. Each iteration:
   - Build `std::vector<pollfd>`: Listener fd (`POLLIN`) + each active `Connection` (`POLLIN` unless backpressured/closing, plus `POLLOUT` when output buffer is non-empty).
   - Call `::poll(fds.data(), fds.size(), timeoutMs)` (retrying `EINTR`).
   - On listener readability: Accept in a loop until `EAGAIN`/`EWOULDBLOCK`, set each client `O_NONBLOCK`, and register its `Connection`.
   - On client readiness: Handle `POLLERR`/`POLLHUP`/`POLLNVAL`, `POLLIN`, and `POLLOUT`; remove and destroy any closed connection (RAII closes the FD).
3. Provide a clean `Stop()` method so tests and shutdown handlers can terminate the loop deterministically.

**Verify (end-to-end loopback tests in `tests/server_e2e_test.cpp`):**
- [ ] **Byte-at-a-time send:** Client sends a command 1 byte per `send()` and receives the exact reply.
- [ ] **Pipelining:** Client sends 50 commands back-to-back before reading and receives all 50 replies in exact order.
- [ ] **Mid-command disconnect:** Client sends half a command and closes; server cleans up and serves other clients normally.
- [ ] **100 parallel clients:** 100 concurrent sockets run `SET`/`GET`/`PING` simultaneously on the single thread.
- [ ] **Slow / non-reading client:** One client never reads replies while other clients keep getting fast responses, and the slow client hits the output-buffer limit cleanly without stalling or OOMing the server.
