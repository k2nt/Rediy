# Milestone 2: RESP2 Protocol

**Goal:** Build a socket-free RESP2 reply encoder and incremental request parser in `src/resp2/`, then wire them into `TcpServer` so `redis-cli` can execute `PING` and `ECHO`.
**Reference:** [DESIGN.md](../DESIGN.md) Sections 4.3, 4.4, 7, and 9.

**Dependency rule:** Nothing in `src/resp2/` may include POSIX or socket headers.

---

## Checkpoint 2.1: `Rediy_core` library target

**What to build:**
1. Add a `Rediy_core` static library target in `CMakeLists.txt` with `PUBLIC` include directory `${CMAKE_CURRENT_SOURCE_DIR}/src` and strict warning flags.
2. Link both `Rediy` and `Rediy_tests` to `Rediy_core`.

**Why it matters:** Keeps `resp`, `store`, and `commands` compiled once and shared cleanly between the server binary and unit tests.

**Verify:**
- [ ] `cmake --build --preset debug && ctest --preset debug` passes with zero warnings.

---

## Checkpoint 2.2: RESP2 reply types and append-style encoder

**Why this exists:** The server must be able to return different kinds of values.
A successful command may return a simple status string (`+OK`), a binary-safe
value, an integer, no value, or a nested collection. These six types are the
reply vocabulary needed by the later milestones.

The encoder models replies as values, then provides one function that handles
all variants. A command can construct a `Reply` without knowing where its bytes
will eventually be sent.

**What to build:**
1. Create `src/resp2/reply.h` defining the 6 RESP2 reply structs in `namespace Resp2`:
   - `SimpleString { std::string value; }` → `+<value>\r\n`
   - `Error { std::string value; }` → `-<value>\r\n`
   - `Integer { std::int64_t value; }` → `:<value>\r\n`
   - `BulkString { std::string value; }` → `$<len>\r\n<bytes>\r\n`
   - `NullBulk {}` → `$-1\r\n`
   - `Array { std::vector<Reply> elements; }` → `*<count>\r\n...`
2. Wrap the `std::variant` in a forward-declared `struct Reply` so `Array` can hold `std::vector<Reply>` recursively.
3. Create `src/resp2/encoder.h` and `src/resp2/encoder.cpp` implementing `void AppendEncoded(const Reply& reply, std::string& out);` using `std::visit`.

**Why bulk strings exist:** A bulk string is a length-prefixed byte sequence:
`$<byte count>\r\n<bytes>\r\n`. The declared length lets the receiver preserve
bytes such as `'\0'` and `"\r\n"` instead of treating them as delimiters.
Distinguish `$0\r\n\r\n` (an empty string) from `$-1\r\n` (null/no value).

**Modern C++, performance, and security focus:**
- **Performance:** Append directly to `out` to avoid intermediate string allocations on nested arrays and pipelined replies.
- **Security:** Reject `\r` or `\n` in `SimpleString` and `Error` (throw `std::invalid_argument`) to prevent RESP frame injection.
- **Binary safety:** Encode `BulkString` using `value.size()` and `out.append(value)` (never `c_str()`, since values may contain `'\0'` and `"\r\n"`).

**Verify (`tests/resp_encoder_test.cpp`):**
- [ ] All 6 reply types encode to exact RESP2 wire bytes (including empty `BulkString` `"$0\r\n\r\n"`, `NullBulk` `"$-1\r\n"`, and empty `Array` `"*0\r\n"`).
- [ ] Binary `BulkString` containing `'\0'` and `"\r\n"` round-trips intact.
- [ ] `Integer` edge cases: `0`, `-1`, `-2`, `INT64_MIN`, `INT64_MAX`.
- [ ] Nested `Array` encodes recursively.
- [ ] `\r` or `\n` inside `SimpleString` or `Error` throws `std::invalid_argument`.
- [ ] Consecutive `AppendEncoded()` calls append to `out` without overwriting.

---

## Checkpoint 2.3: Incremental RESP2 request parser

**Why this exists:** TCP provides a byte stream, not message boundaries. One
`recv()` may contain part of a command, several complete commands, or both.
The parser therefore needs to recognize “incomplete” separately from “invalid”
and report exactly how many bytes belong to the completed command.

Rediy accepts the normal Redis command shape: a nonempty **array of bulk
strings**:

```text
*3\r\n
$3\r\nSET\r\n
$7\r\ncounter\r\n
$2\r\n42\r\n
```

This represents the command arguments `{"SET", "counter", "42"}`. Every
argument is a byte string because numbers still arrive as textual command
arguments; the command-specific handler decides that `"42"` means an integer.
Bulk strings also preserve arbitrary binary arguments and embedded `\r\n`.

Generic RESP2 syntax can represent an array of integers, but that is not the
standard Redis command request shape. Supporting mixed element types would
force every command handler to manage a variant and repeatedly define which
RESP types it accepts. This milestone intentionally implements the smaller
command protocol, and rejects inline commands such as `"PING\r\n"`.

**What to build:**
1. Create `src/resp2/parser.h` and `src/resp2/parser.cpp` in `namespace Resp2`.
2. Parse RESP2 arrays of bulk strings (`*<count>\r\n$<len>\r\n<bytes>\r\n...`) from a `std::string_view`, returning `std::expected<std::optional<ParsedCommand>, ParseError>`:
   - `std::optional` engaged → complete `args` + `bytesConsumed`.
   - `std::nullopt` → incomplete, need more bytes.
   - `std::unexpected(ParseError)` → protocol error or limit exceeded.
3. Parse lengths with `std::from_chars` and enforce configurable `ParseLimits` (`maxArgs` ~1024, `maxBulkSizeBytes` 1–8 MB).

**Security & edge-case focus:**
- Reject inline (plain-text) requests: Input not starting with `'*'` is a protocol error.
- Check `count > limits.maxArgs` and `bulkLen > limits.maxBulkSizeBytes` **before** allocating or reserving memory.
- Avoid integer overflow on bounds checks: Compare `input.size() - pos < bulkLen + 2` rather than `pos + bulkLen + 2 > input.size()`.
- Reject negative lengths, non-digit characters, leading/trailing spaces, empty `*0\r\n` arrays, and missing/invalid `\r\n` terminators.
- Extract bulk bytes by length (`substr(pos, bulkLen)`), never by scanning for `\r\n`.

**Result semantics:**
- Complete command: Return the parsed arguments and `bytesConsumed` so the
  caller can erase or skip that prefix and parse another pipelined command.
- Incomplete command: Return no command and make no permanent progress. The
  caller must retain the bytes and retry after receiving more data.
- Protocol error or limit violation: Return `ParseError`; connection code can
  send an error reply and close the connection.

The parser must remain socket-free. It interprets a `std::string_view`, while
the `TcpServer` remains responsible for receiving, buffering, and retaining
incomplete input.

**Verify (`tests/resp_parser_test.cpp`):**
- [ ] Valid single commands (`PING`, `ECHO hello`), empty bulk argument (`$0\r\n\r\n`), and binary payload containing `'\0'` and `"\r\n"`.
- [ ] **Byte-by-byte fragmentation:** Every prefix `0..size-1` returns "need more bytes"; full buffer returns the exact command.
- [ ] **Concatenation / pipelining:** Two commands in one buffer parse sequentially using `bytesConsumed`.
- [ ] Malformed and hostile inputs: Inline `"PING\r\n"`, negative lengths, non-numeric lengths, overflowing lengths, `count > maxArgs`, `bulkLen > maxBulkSizeBytes`, corrupted trailing CRLF.

---

## Checkpoint 2.4: Wire `src/resp2/` into `TcpServer`

**What to build:**
1. Maintain a per-client `std::string inputBuffer` in `TcpServer::handleClient()` across `recv()` calls, enforcing a hard max input-buffer cap.
2. After each `recv()`, parse in a loop (`offset` advancing by `bytesConsumed`):
   - Handle `PING` (0 args → `+PONG`, 1 arg → bulk echo, >1 arg → arity error).
   - Handle `ECHO <msg>` (1 arg → bulk echo, else arity error).
   - Match command names case-insensitively (`ping`, `PiNg`, `PING`).
   - Unknown commands and wrong arity return an error reply and **keep the connection open**.
   - Protocol errors or input-buffer overflow encode an error reply, send it, and **close the connection**.
3. Erase the consumed prefix once per batch (`inputBuffer.erase(0, offset)`).

**Verify:**
- [ ] `redis-cli -p 5123 PING`, `redis-cli -p 5123 ping "hello world"`, and `redis-cli -p 5123 ECHO hi` return expected replies.
- [ ] `redis-cli -p 5123 ECHO` and `redis-cli -p 5123 UNKNOWN` return errors while keeping the session open.
- [ ] Pipelined raw test via `nc` returns both replies in order.
- [ ] Inline `"PING\r\n"` via `nc` returns `-ERR ...` and closes the connection without affecting the server.
