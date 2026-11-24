# MiniOS

MiniOS is an educational operating system simulator for learning OS concepts and practicing C++ and Linux development. It runs as a user-space program. The initial executable prints a startup message.

## Technology stack

C++17, CMake 3.21 or later, GNU Make, and CTest. The presets target Ubuntu and WSL2. GDB can be used for debugging.

## Project structure

- `src/` contains the entry point and directories reserved for future simulator modules.
- `include/` is reserved for shared headers.
- `tests/` is reserved for automated tests.
- `docs/` contains learning notes, planning, and progress records.
- `scripts/` is reserved for project scripts.

## Build and run

From the project root, configure and build each preset, then run its executable.

```sh
cmake --preset debug
cmake --build --preset debug
./build/debug/MiniOS

cmake --preset release
cmake --build --preset release
./build/release/MiniOS
```

Run `ctest --preset debug -N` or `ctest --preset release -N` to list registered tests. The initial scaffold registers zero tests.

See the [roadmap](docs/progress/roadmap.md) and [progress tracker](docs/progress/tracker.md).
