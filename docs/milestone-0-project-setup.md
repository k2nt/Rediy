# Milestone 0: Project Setup

**Goal:** Set up a repeatable C++23 CMake + Ninja + GoogleTest workspace using GNU `g++` with strict compiler warnings enabled.  
**Reference:** [DESIGN.md](../DESIGN.md) Sections 8 and 9.

---

## Checkpoint 0.1: CMake project and presets

**Why this checkpoint:** CMake records how every target is configured so builds
are repeatable instead of depending on manually typed compiler commands. C++23
and GNU `g++` are fixed here, and strict warnings turn likely mistakes into
visible feedback before networking or data-structure bugs obscure them.

**What to build:**
1. Create `CMakeLists.txt` requiring CMake 3.25+ and C++23 (`CMAKE_CXX_STANDARD 23`, `CMAKE_CXX_STANDARD_REQUIRED ON`, `CMAKE_CXX_EXTENSIONS OFF`).
2. Add `CMakePresets.json` with `debug` and `release` presets using Ninja and GNU `gcc`/`g++`, exporting `compile_commands.json` for editor tooling.
3. Enable strict compiler warnings on all targets: `-Wall -Wextra -Wpedantic -Wconversion -Wshadow`.
4. Add a minimal `src/main.cpp` for the `Rediy` executable.

**Why it matters:** Strict warnings from day one catch narrowing conversions (`-Wconversion`) and shadowed variables (`-Wshadow`) before the codebase grows.

**Verify:**
- [ ] `cmake --preset debug && cmake --build --preset debug` succeeds with zero warnings.
- [ ] `./build/debug/bin/Rediy` runs and exits cleanly.

---

## Checkpoint 0.2: GoogleTest integration and C++23 library check

**Why this checkpoint:** Tests are cheapest while the project is still small.
Adding CTest and GoogleTest now establishes one command for all future
verification. The feature check also distinguishes C++ language mode from
standard-library support: Selecting C++23 does not guarantee that the
installed library implements `<expected>`, `<format>`, and `<span>`.

**What to build:**
1. Wire `CTest` and GoogleTest via `FetchContent` in `CMakeLists.txt` behind `BUILD_TESTING`.
2. Add a `Rediy_tests` target with a `tests/smoke_test.cpp` using `gtest_discover_tests`.
3. Verify your compiler/stdlib supports the C++23 features Rediy relies on (`<expected>`, `<format>`, `<span>`).

**Why it matters:** Confirming C++23 standard library support early prevents surprises in Milestone 2 when `std::expected` is introduced.

**Verify:**
- [ ] `ctest --preset debug` discovers and passes the smoke test.
- [ ] `cmake --preset release && cmake --build --preset release && ctest --preset release` also succeeds.

---

## Checkpoint 0.3: Logging foundation

**Why this checkpoint:** Networking failures are difficult to diagnose without
timing and context, but global `std::cout` makes behavior hard to test. Injecting
an output stream keeps logging useful in production and deterministic in unit
tests. Colors are presentation only and can never become part of a test's
semantic output.

**What to build:**
1. Add a small, testable `Logging::Logger` (`src/logging/`) that writes timestamped log lines to an injected `std::ostream&` (defaulting to `std::cout` in `main.cpp`, and `std::ostringstream` in tests).
2. Support `Debug`, `Info`, `Warning`, and `Error` levels with optional terminal colors.
3. Add `tests/logging_test.cpp` verifying formatting with and without color, plus stream error propagation.

**Why it matters:** Injecting `std::ostream&` makes logging deterministic and unit-testable without capturing global stdout.

**Verify:**
- [ ] `ctest --preset debug` passes all logging tests.
