# Kernal — a microkernel built from scratch in C

Kernal is a from-scratch, freestanding microkernel written in C, built
incrementally from Termux (no IDE, no heavy toolchains).

## Design
- **Language:** C (freestanding, no libc assumed — we provide the basics)
- **Architectures:** aarch64 first (Android phones), x86_64 support planned
- **Build:** plain `make` with gcc/clang cross or native targets

## Day 1 — Core (built 2026-12-29)
- `kernal/include/` — headers: types, errors, memory, processes, scheduler
- `kernal/core/` — memory allocator, process table, scheduler
- `kernal/arch/aarch64/` — aarch64 stubs (boot + MMU hooks, fleshed out daily)
- `kernal/build/` — Makefile, freestanding flags

## Roadmap (15 min/day)
- Day 1: memory allocator + process table + scheduler core
- Day 2: kernel heap expansion + syscall boundary
- Day 3: interrupt handling + timers
- Day 4: aarch64 boot (kernel entry, page tables)
- Day 5: context switching + IPC basics

## Build
```sh
cd kernal
make            # builds host test binary
make clean
```