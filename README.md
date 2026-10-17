# MiniOS

MiniOS is an educational operating system simulator project. It is intended
to help explore operating system concepts by implementing modules one at a
time. At this starting point, it only builds and runs a small readiness
message; no operating system functionality has been implemented yet.

## Prerequisites

- CMake 3.16 or newer
- A C++17-compatible compiler, such as GCC

## Initial Structure

```text
MiniOS/
├── src/
│   ├── main.cpp
│   ├── process/
│   ├── memory/
│   ├── filesystem/
│   └── scheduler/
├── include/
├── tests/
├── docs/
├── CMakeLists.txt
├── .gitignore
└── README.md
```

## Configure, Build, and Run

From the project root, run:

```sh
cmake -S . -B build
cmake --build build
./build/MiniOS
```

The program prints:

```text
MiniOS development environment is ready!
```