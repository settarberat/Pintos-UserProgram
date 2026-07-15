# Pintos — User Programs Project

Implementation of the **User Programs** project for Dokuz Eylul University OS Course, a teaching operating system for x86, developed as part of an Operating Systems course. Builds on the Threads project to add support for loading and running user-level processes. All test cases pass with full marks.

## Overview

This project transforms the kernel from one that only runs kernel threads into one capable of loading, executing, and managing user programs — including argument passing, a full system call interface, safe user memory access, and correct process lifecycle management.

## Features Implemented

### 1. Argument Passing
Command-line arguments are parsed and pushed onto the user stack following the standard C calling convention (correct order, word alignment, `argv`/`argc` setup) before a process begins execution.

### 2. System Call Interface
Implemented a complete syscall handler covering:
- **Process control:** `halt`, `exit`, `exec`, `wait`
- **File operations:** `create`, `remove`, `open`, `filesize`, `read`, `write`, `seek`, `tell`, `close`

Each syscall validates all user-provided pointers and arguments before use.

### 3. User Memory Validation
All memory addresses passed from user space are rigorously validated before being dereferenced by the kernel, preventing invalid or malicious pointers from crashing or compromising the kernel. Invalid accesses are detected and cause the offending process to terminate cleanly with exit code -1.

### 4. Process Lifecycle Synchronization
Designed a **three-semaphore synchronization model** to correctly manage parent-child process relationships:
- Ensures a parent's `exec()` call waits until the child has finished loading (and knows whether loading succeeded).
- Ensures `wait()` correctly blocks until the specific child exits, retrieves its exit status exactly once, and handles orphaned or already-exited children correctly.
- Prevents race conditions and use-after-free bugs around process exit and cleanup.

## Test Results

All provided test cases pass, covering:
- Argument passing (`args-none`, `args-multiple`, etc.)
- Syscall correctness and robustness (`sc-bad-arg`, `sc-bad-sp`, bad pointer tests)
- Process execution and waiting (`exec-*`, `wait-*`)
- File descriptor and I/O syscalls (`open-*`, `read-*`, `write-*`, `close-*`)

## Build & Run

```bash
cd userprog
make
cd build
pintos -- -q run 'echo x'
```

To run the full test suite:

```bash
make check
```

## Environment

- **OS:** WSL2 (Ubuntu) on Windows
- **Compiler:** gcc-11
- **Tools:** Docker, VS Code
- **Base framework:** Stanford CS140 Pintos (builds on the Threads project)

## Design Documentation

A detailed design document (`DESIGNDOC`), covering data structures, algorithms, synchronization strategy, and rationale for each design decision, is included in this repository.

## Notes

This project was completed for academic purposes as part of a university Operating Systems course. Shared for portfolio purposes; please respect your institution's academic integrity policy if referencing this code for coursework.
