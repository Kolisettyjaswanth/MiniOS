# MiniOS

MiniOS is an educational operating system simulator implemented as a C++17 user-space program. Phase 1 provides the command-driven terminal shell and navigation placeholders. Phase 2 adds deterministic process management. MiniOS does not boot a kernel, execute host commands, access privileged operations, or use real operating-system processes for its simulated process table.

## Current capabilities

- Interactive CMD-style prompt: `MiniOS:\>`.
- Case-insensitive command names, whitespace-separated arguments, and clear validation messages.
- `help`, `cls`, `version`, and `exit` commands.
- Eight phase-labelled placeholders for Phase 3 through Phase 10 topics.
- Process creation, inspection, dispatch, preemption, blocking, waking, and termination.
- Process table and ready/waiting queues with deterministic single-CPU invariants.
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
include/process/             Process and process manager public declarations
src/main.cpp                 Small platform entry point
src/cli/                     Parser and shell implementation
src/process/                 Process manager implementation
tests/                       Parser, shell, process manager, and end-to-end tests
tests/data/                  Deterministic end-to-end input sessions
docs/architecture/           Phase 1 architecture notes
docs/progress/               Roadmap and implementation tracker
CMakeLists.txt               Targets, warnings, and CTest registration
CMakePresets.json            Debug and Release build presets
```

The shell owns one `ProcessManager` for the duration of a CLI session. `ProcessManager` has no input/output dependency: it owns an ordered PID-to-PCB table, FIFO ready and waiting queues, and the optional running PID. The shell parses and validates command text, then calls this API and formats results. The manager applies state and queue changes; it does not select scheduling policies or advance simulated time.

Additional engineering notes are maintained locally and are not part of the public repository.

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

| Command | Behavior |
| --- | --- |
| `help` | List all commands |
| `cls` | Clear an interactive ANSI terminal |
| `version` | Display version 0.1.0 |
| `process` | Process management help |
| `process help` | Display process subcommands |
| `process create NAME ARRIVAL BURST PRIORITY` | Create a Ready process; burst must be greater than zero |
| `process list` | List all PCBs in PID order |
| `process info PID` | Inspect a PCB, including its simulated context |
| `process dispatch [PID]` | Run a Ready process, or the ready-queue front when PID is omitted |
| `process preempt` | Save the running context and return the process to Ready |
| `process block` | Save the running context and move the process to Waiting |
| `process wake PID` | Move a Waiting process to Ready |
| `process terminate PID` | Terminate a Ready, Waiting, or Running process |
| `process queues` | Display ready and waiting queue contents |
| `process running` | Display the current running process |
| `process context` | Display the current process's simulated context |
| `process reset` | Clear processes and queues; restart PID assignment at 1 |
| `cpu` | CPU Scheduling placeholder (Phase 3) |
| `memory` | Memory Management placeholder (Phase 4) |
| `paging` | Paging and Page Replacement placeholder (Phase 5) |
| `thread` | Threads and Synchronization placeholder (Phase 6) |
| `deadlock` | Deadlock Management placeholder (Phase 7) |
| `fs` | Virtual Filesystem placeholder (Phase 8) |
| `disk` | Disk Scheduling placeholder (Phase 9) |
| `linux` | Linux and System Calls placeholder (Phase 10) |
| `exit` | Exit successfully |

Command names are case-insensitive; process subcommands and names retain their supplied case. Numeric fields are unsigned 64-bit decimal values, and CPU burst must be positive. Process state persists across commands in one shell session. Arrival time is recorded as metadata only: there is no simulation clock and no CPU time elapses. Dispatch, preemption, blocking, and waking leave the PCB's simplified context unchanged. It starts at PC 0 with eight zero-valued registers; there is currently no command or manager API to seed nonzero context or execute simulated instructions, so nonzero context restoration is not demonstrated. These are educational data fields, not actual CPU register values. This phase does not complete a process from its burst length. MiniOS does not implement quoting, pipes, redirection, or host shell execution.

## Example session

```text
MiniOS [Version 0.1.0]
Educational Operating System Simulator

Type 'help' for available commands.

MiniOS:\>version
MiniOS Version 0.1.0
MiniOS:\>process create P1 0 10 2
Created PID 1 (P1) in Ready state.
MiniOS:\>process create P2 0 5 1
Created PID 2 (P2) in Ready state.
MiniOS:\>process dispatch 1
Dispatched PID 1; simulated context restored (PC=0).
MiniOS:\>process block
PID 1 context saved; state is Waiting.
MiniOS:\>process wake 1
PID 1 is now Ready.
MiniOS:\>process queues
Ready queue: 2 1
Waiting queue: (empty)
MiniOS:\>process reset
Process simulation reset; process table and queues are empty, next PID is 1.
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

The parser, shell, and process manager tests use explicit checks that remain active in Release builds. The `cli_end_to_end` test runs the built executable using checked-in scripted input. Each Debug and Release preset registers four tests. Configure and build a preset before running its tests.

## Roadmap and limitations

Phase 2 implements process management only. CPU scheduling, memory management, paging, synchronization, deadlock management, filesystems, disk scheduling, and Linux/system-call topics remain placeholders. Scheduling policies and metrics are intentionally outside Phase 2.

MiniOS is an educational simulator, not an actual kernel. The CMD-like prompt is decorative and does not represent a Windows path or drive.
