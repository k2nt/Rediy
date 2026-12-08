# Milestone 1: Client-Server Connection

**Goal:** Build a blocking single-client IPv4 TCP server with RAII descriptor ownership and solid POSIX error handling so `redis-cli -p 5123 PING` returns `PONG`.  
**Reference:** [DESIGN.md](../DESIGN.md) Sections 2.1, 6, and 9.

*(Note: This blocking loop is an intentional stepping stone; Milestone 4 replaces it with a non-blocking `poll()` event loop while reusing `UniqueFd` and the socket setup.)*

---

## Checkpoint 1.1: RAII file descriptor (`UniqueFd`)

**Why this checkpoint:** POSIX descriptors are integer handles with manual
ownership; forgetting `close()` leaks resources, while closing twice can close
an unrelated descriptor reused by the OS. `UniqueFd` makes scope determine
ownership and move operations transfer ownership without duplicating it.

**What to build:**
1. Create `src/net/unique_fd.h` and `src/net/unique_fd.cpp`.
2. Make `UniqueFd` move-only (delete copy constructor and copy assignment; implement `noexcept` move constructor and move assignment using `std::exchange(m_fd, -1)`).
3. Close the owned descriptor in `~UniqueFd()` when `m_fd >= 0`, ignoring `::close()` errors and never throwing from a destructor.

**Modern C++ focus:** Rule of Five, RAII ownership, `noexcept` moves, self-assignment safety.

**Verify:**
- [ ] `tests/unique_fd_test.cpp` uses real `::pipe()` descriptors and `::fcntl(fd, F_GETFD)` to verify empty construction, automatic close on scope exit, move construction, move assignment (closes previous FD), and self-move safety.

---

## Checkpoint 1.2: Blocking TCP listener and `+PONG` echo loop

**Why this checkpoint:** This is the smallest complete network slice: Listen,
accept a peer, receive bytes, and write a response. It intentionally serves one
client at a time so descriptor ownership and partial I/O can be understood
before the event-loop state machine is introduced.

**What to build:**
1. Add `TcpServerConfig` (`address = "127.0.0.1"`, `port = 5123`, `maxConnections`, `readBufferSizeBytes`, `reuseAddress = true`) and constants in `src/net/constant/constant.h`.
2. Build `TcpServer` (`src/net/tcp_server.h`, `src/net/tcp_server.cpp`):
   - Create an `AF_INET`, `SOCK_STREAM` socket wrapped in `UniqueFd`.
   - Set `SO_REUSEADDR` before `::bind()`.
   - Bind to `127.0.0.1:<port>` using `::inet_pton()` and `htons()`, then call `::listen()`.
   - In `Run()`, accept one client at a time, read in a loop until EOF (`recv() == 0`), and reply `+PONG\r\n` using a partial-write loop (`std::span<const char>` + `subspan`).

**Security & performance focus:**
- Localhost-only default (`127.0.0.1`) since Rediy has no authentication.
- Loop on `::send()` until the entire span is written; TCP writes can be partial.
- A blocking server cannot serve another client while this client is idle, but
  that limitation is temporary and is removed in Milestone 4.

**Verify:**
- [ ] Run `./build/debug/bin/Rediy` and execute `redis-cli -p 5123 PING` → returns `PONG`.
- [ ] Disconnect and reconnect a second client; confirm the server continues serving.

---

## Checkpoint 1.3: Signal handling, error classification, and unit tests

**Why this checkpoint:** Syscalls fail for different reasons, and treating all
errors alike is dangerous. Some errors are interruptions, some indicate a
temporary resource shortage, and some mean the listener can no longer work.
Classifying errors separately prevents busy loops and keeps one client's
failure from terminating the whole server.

**What to build:**
1. Ignore `SIGPIPE` in `src/main.cpp` so writing to a closed peer returns `EPIPE` instead of terminating the process.
2. Isolate per-client `std::system_error` inside `TcpServer::Run()`'s client-handling block so a peer reset/disconnect closes only that client.
3. Retry `EINTR` on `::accept()`, `::recv()`, and `::send()` (saving `const int err = errno;` before any logging).
4. Separate pure logic from syscalls (**functional core, imperative shell**):
   - `ValidateTcpServerConfig` (`src/net/tcp_server_config.cpp`) validates `address`, `maxConnections`, and `readBufferSizeBytes` up front before `bind()`.
   - `ClassifyAcceptError(int err)` (`src/net/socket_error.h`) classifies `man 2 accept` errors into `Retry` (`EINTR`, `ECONNABORTED`, `EPROTO`), `Backoff` (`EMFILE`, `ENFILE`, `ENOBUFS`, `ENOMEM`), and `Fatal` (`EBADF`, `EINVAL`, `ENOTSOCK`, `EFAULT`, `EOPNOTSUPP`, `EWOULDBLOCK`).
5. Add `tests/tcp_server_test.cpp` covering config validation, `ClassifyAcceptError`, and real loopback `bind()` errors (`EADDRINUSE`, `EADDRNOTAVAIL`).
6. *(Optional)* Add `--port <n>` CLI parsing in `src/main.cpp` (supporting `--port 0` via `::getsockname()`).

**Verify:**
- [ ] `cmake --build --preset debug && ctest --preset debug` passes all unit tests with zero warnings.
- [ ] Optional `EMFILE` test: Run `(ulimit -n 4 && ./build/debug/bin/Rediy)` and connect with `nc 127.0.0.1 5123`; confirm backoff warning logs appear without spinning at 100% CPU or crashing.
