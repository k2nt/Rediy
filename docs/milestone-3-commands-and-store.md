# Milestone 3: Commands and Store

**Goal:** Build the socket-free in-memory KV store (with injectable `steady_clock` and lazy expiry) and command dispatcher so `redis-cli` can run all MVP commands (`PING`, `ECHO`, `SET`, `GET`, `DEL`, `EXISTS`, `EXPIRE`, `TTL`).  
**Reference:** [DESIGN.md](../DESIGN.md) Sections 2.1, 4.1, 4.2, 4.5, 7, and 9.

**Dependency rule:** `src/store/` and `src/commands/` must have zero socket dependencies.

**Architecture context:** Keep protocol bytes, command decisions, and storage
state in separate layers. The TCP layer should ask for parsing; the parser
should produce arguments; the dispatcher should interpret command semantics;
the store should manage values and expiry. This separation makes command and
store behavior testable without opening sockets.

---

## Checkpoint 3.1: Injectable clock and transparent-hash KV store

**Why this checkpoint:** The store is the command system's stateful core. A
clock abstraction makes expiry tests deterministic, and transparent hash
lookups allow handlers to query with `std::string_view` without allocating a
temporary `std::string` for every operation.

**What to build:**
1. Create `src/store/clock.h` defining a monotonic clock abstraction using `std::chrono::steady_clock::time_point` (real clock for production, controllable `FakeClock` for tests—tests never call `sleep`).
2. Create `src/store/store.h` and `src/store/store.cpp`:
   - Backed by `std::unordered_map<std::string, Entry, TransparentHash, TransparentEqual>` so lookups by `std::string_view` do not allocate a temporary `std::string`.
   - `Entry` holds `std::string value` and `std::optional<TimePoint> expiresAt`.
   - Implement `Set`, `Get`, `Del`, `Exists`, `Expire`, and `Ttl`.

**Modern C++ & performance focus:**
- Transparent hashing (`using is_transparent = void;`) avoids heap allocations on every `GET`/`EXISTS`/`TTL` lookup.
- Use `steady_clock` (never `system_clock`) so NTP/wall-clock jumps cannot break TTLs.
- **Lifetime rule:** If `Get()` returns `std::optional<std::string_view>`, any subsequent mutation to the store invalidates that view—copy it into the `Resp2::Reply` immediately.

**Verify (`tests/store_test.cpp`):**
- [ ] `Set` and `Get` round-trip normal and binary (`\0`, `\r\n`) keys/values.
- [ ] `Set` overwrites an existing value and clears any existing TTL.
- [ ] `Del` removes keys and returns the count actually removed.
- [ ] `Exists` counts existing keys, including duplicates when the same key is passed twice (Redis behavior).

---

## Checkpoint 3.2: Lazy expiry and `TTL` semantics

**Why this checkpoint:** Expiry can be checked when a key is accessed without
background work. This is the simple, correct first implementation: Expired
entries become invisible at their deadline, while active reclamation of
never-accessed keys is deferred to Milestone 5.

**What to build:**
1. On every read/check/write (`Get`, `Exists`, `Expire`, `Ttl`, `Del`), check whether `expiresAt` is set and `now >= *expiresAt`: If expired, erase the entry immediately and treat it as missing.
2. Implement `Expire(key, seconds)`:
   - Return `0` if missing/expired.
   - If `seconds <= 0`, delete the key immediately and return `1` (matching Redis).
   - Otherwise set `expiresAt = now + seconds` and return `1`.
3. Implement `Ttl(key)`:
   - Return `-2` if missing or expired.
   - Return `-1` if the key exists with no TTL.
   - Otherwise return remaining seconds rounded to the nearest second (matching Redis).

**Verify (`tests/store_test.cpp` with `FakeClock`):**
- [ ] Key is visible before deadline, vanishes at `now == expiresAt` and `now > expiresAt`.
- [ ] `TTL` returns `-2` for missing/expired keys, `-1` for persistent keys, and nearest-second rounded values for expiring keys.
- [ ] `SET` on a key with a TTL clears the TTL (`TTL` becomes `-1`).
- [ ] `EXPIRE` with `<= 0` deletes an existing key and returns `1`.
- [ ] Guard against `std::chrono` overflow on huge `EXPIRE` values.

---

## Checkpoint 3.3: Command dispatcher and MVP handlers

**Why this checkpoint:** Parsing identifies a vector of arguments, but command
names and types still need interpretation. Centralizing case normalization,
arity validation, integer conversion, and handler lookup prevents this logic
from leaking into `TcpServer`.

**What to build:**
1. Create `src/commands/dispatcher.h` and `src/commands/dispatcher.cpp`.
2. Build a handler table mapping uppercase command names to `{arity, handler}`:
   - Redis arity convention: Positive `N` means exact argument count (including command name); negative `-N` means "at least `N` arguments" (for example `PING` is `-1`, `ECHO` is `2`, `SET` is `3`, `GET` is `2`, `DEL` is `-2`, `EXISTS` is `-2`, `EXPIRE` is `3`, `TTL` is `2`).
3. Uppercase the command name once, look it up, validate arity, and call the pure handler `(Store&, std::span<const std::string>) -> Resp2::Reply`.
4. Parse integer arguments (`EXPIRE` seconds) with `std::from_chars`; reject non-integers or out-of-range values with Redis-style `"ERR value is not an integer or out of range"`.

**Verify (`tests/dispatcher_test.cpp`):**
- [ ] Case-insensitive command names (`set`, `Set`, `SET`).
- [ ] Unknown command returns `"ERR unknown command ..."`.
- [ ] Wrong arity for each command returns `"ERR wrong number of arguments ..."`.
- [ ] Invalid / overflowing integer for `EXPIRE` returns integer error.
- [ ] End-to-end command sequences (`SET` → `GET` → `EXPIRE` → advance fake clock → `GET` returns `NullBulk` and `TTL` returns `-2`).

---

## Checkpoint 3.4: Wire `Store` and `Dispatcher` into `TcpServer`

**Why this checkpoint:** Only now are the protocol and command layers complete
enough to connect. `TcpServer` should coordinate `parse → dispatch → encode`;
it should not duplicate command semantics or store rules.

**What to build:**
1. Own a `Store` and `Dispatcher` in `TcpServer` (replacing the inline `PING`/`ECHO` handling from Milestone 2).
2. Pass each parsed command to `Dispatcher::Dispatch(...)` and encode the returned `Resp2::Reply`.

**Verify:**
- [ ] Run `Rediy` and test `SET`, `GET`, `EXISTS`, `EXPIRE`, `TTL`, `DEL`, `PING`, and `ECHO` interactively with `redis-cli -p 5123`.
- [ ] Confirm invalid commands and bad arguments return errors without disconnecting `redis-cli`.
