# MiniOS

MiniOS is an educational operating system simulator implemented as a C++17 user-space program. Phase 1 provides a command-driven terminal shell and navigation placeholders. It does not boot a kernel, execute host commands, access privileged operations, or simulate the future OS modules yet.

## Current capabilities

- Interactive CMD-style prompt: `MiniOS:\>`.
- Case-insensitive command names, whitespace-separated arguments, and clear validation messages.
- `help`, `cls`, `version`, and `exit` commands.
- Nine phase-labelled placeholders for future operating system topics.
- EOF-aware, stream-based shell that can be tested without a keyboard.
- CTest coverage for parsing, shell behavior, and complete executable sessions.

## Technology

- C++17
- CMake 3.21 or later
- Unix Makefiles / GNU Make
- CTest
- GCC or Clang warning flags (`-Wall -Wextra -Wpedantic`); MSVC `/W4`
- GDB is optional for interactive debugging

## Project structure

```text
include/cli/                 CLI public declarations
src/main.cpp                 Small platform entry point
src/cli/                     Parser and shell implementation
tests/                       Parser, shell, and end-to-end tests
tests/data/                  Deterministic end-to-end input sessions
docs/architecture/           Phase 1 architecture notes
docs/progress/               Roadmap and learning/implementation tracker
CMakeLists.txt               Targets, warnings, and CTest registration
CMakePresets.json            Debug and Release build presets
```

Architecture and learning notes are maintained locally and are not part of the public repository.

## Build and run

From the project root:

```sh
cmake --preset debug
cmake --build --preset debug
./build/debug/MiniOS
```

For an optimized Release build:

```sh
cmake --preset release
cmake --build --preset release
./build/release/MiniOS
```

Use `help` inside MiniOS to list commands and `exit` to leave. End-of-file (Ctrl+D in a terminal) also exits successfully. `cls` emits ANSI clear/home control codes only when the executable detects an interactive ANSI-capable terminal; with redirected output it prints an explanatory message instead.

## Commands

| Command | Phase 1 behavior |
| --- | --- |
| `help` | List all commands |
| `cls` | Clear an interactive ANSI terminal |
| `version` | Display version 0.1.0 |
| `process` | Process Management placeholder (Phase 2) |
| `cpu` | CPU Scheduling placeholder (Phase 3) |
| `memory` | Memory Management placeholder (Phase 4) |
| `paging` | Paging and Page Replacement placeholder (Phase 5) |
| `thread` | Threads and Synchronization placeholder (Phase 6) |
| `deadlock` | Deadlock Management placeholder (Phase 7) |
| `fs` | Virtual Filesystem placeholder (Phase 8) |
| `disk` | Disk Scheduling placeholder (Phase 9) |
| `linux` | Linux and System Calls placeholder (Phase 10) |
| `exit` | Exit successfully |

Phase 1 commands do not accept arguments. Parsing separates arguments for future extensibility, but all current commands reject them. MiniOS does not implement quoting, pipes, redirection, or host shell execution.

## Example session

```text
MiniOS [Version 0.1.0]
Educational Operating System Simulator

Type 'help' for available commands.

MiniOS:\>version
MiniOS Version 0.1.0
MiniOS:\>process
Process Management
This module will be implemented in Phase 2.
MiniOS:\>unknown
'unknown' is not recognized as a MiniOS command.
MiniOS:\>exit
Exiting MiniOS.
```

## Tests

```sh
ctest --preset debug --output-on-failure
ctest --preset release --output-on-failure
```

The parser and shell tests use explicit checks that remain active in Release builds. The `cli_end_to_end` test runs the built executable using checked-in scripted input. Configure and build a preset before running its tests.

## Roadmap and limitations

The roadmap remains: project architecture and CLI; process management; CPU scheduling; memory management; paging; threads and synchronization; deadlock management; virtual filesystem; disk scheduling; Linux and system calls; final integration and interview preparation. Only the Phase 1 shell foundation is implemented. All OS topic commands remain placeholders until their corresponding phases are explicitly started.

MiniOS is an educational simulator, not an actual kernel. The CMD-like prompt is decorative and does not represent a Windows path or drive.
