# CLAUDE.md

A neural network built from scratch in C11 (eventual target: ESP32-S3).

## Project rules

- C11 only, no external libraries (only libc and libm).
- Matrices are a struct `{rows, cols, float *data}` with one flat row-major
  array; element (i, j) is `data[i*cols + j]`.
- Every matrix op gets a unit test in `tests/`.
- Functions check dimensions and fail loudly on mismatch.
- Don't write code the user didn't ask for; explain non-obvious choices.
- The user makes the design decisions; ask when something is ambiguous.

## Layout

- `src/` — sources (`main.c` holds the program's `main`)
- `include/` — headers
- `tests/` — one standalone program per `test_*.c`
- `data/` — datasets, git-ignored except for a placeholder

## Build

- `make` — builds `build/nn`
- `make test` — builds and runs every `tests/test_*.c` as its own program;
  runs all of them, exits non-zero if any fail
- `make asan` — builds into `build/asan/` with
  `-fsanitize=address,undefined -fno-omit-frame-pointer` and runs the tests
- `make clean` — removes `build/`
