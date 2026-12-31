# Devlog

## 2026-12-25 to 12-28 — M1: matrix module
- Matrix struct: flat row-major array, element (i, j) at data[i*cols + j]
- Functions return new matrices; caller must mat_free(). Shape mismatch = programmer bug → abort()
- mat_mul uses i-k-j loop order so the inner loop walks memory sequentially (cache-friendly)
- Fixed: fill_random could return hi (float rounding); rows*cols could overflow size_t → now checked
- Tests: BVA on indexes, non-square/1x1 shapes, death tests via SIGABRT handler + longjmp
- Added GitHub Actions CI: build with -Werror, make test, make asan

## 2026-12-29 — M2 started: MNIST loader
- Downloaded MNIST (PyTorch S3 mirror), building in WSL now (no make on Windows)
- Wrote a hex dump of the first 16 bytes: 00 00 08 03 | 00 00 ea 60 | 00 00 00 1c | 00 00 00 1c
- IDX header is big-endian; read_be_u32 assembles 4 bytes with shifts, so it works on any CPU
- Learned: "rb" not "r" on Windows, functions must be declared before use, CI's -Werror catches ignored fread return values
- Next: magic-number check, load pixels into a Matrix (/255), labels, ASCII-print one digit

## 2026-12-31: M2, MNIST loaders (written myself)
- mnist_load_images: N x 784 Matrix, pixels scaled to [0, 1]; reads one 784-byte image at a time into a reused buffer instead of one 47 MB read
- mnist_load_labels: malloc'd uint8_t array, count returned through an output parameter
- Every error path closes the file and frees what it allocated; bad files return NULL/empty (user error), not abort()
- Never trust sizes from the file: rows*cols must be exactly 784 before reading into the buffer (prevents an overflow)
- Verified: label[0] = 5 and image 0 prints as an ASCII 5 → header parsing, pixel order, row-major indexing, scaling and image/label alignment are all correct
- Bugs I hit and fixed: double fread per loop (skipped every other image), < count-1 off-by-one, error branches without return, fprintf vs printf, int vs size_t (sign-compare fails CI)
- Next: loader test using a tiny fake IDX file (so CI doesn't need MNIST), then M3: forward pass