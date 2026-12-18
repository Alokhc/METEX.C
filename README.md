<div align="center">

<a href="vid/Metex-intro.mp4"><img src="vid/poster.png" alt="Metex: watch the 40-second intro" width="100%"></a>

# Metex

**A pure matrix library in C.**
One struct · six functions · zero allocations · ~60 lines.

![C](https://img.shields.io/badge/C-11-ff2b1f?style=flat-square&labelColor=0b0606)
![deps](https://img.shields.io/badge/dependencies-none-f2eee8?style=flat-square&labelColor=0b0606)
![malloc](https://img.shields.io/badge/mallocs-0-f2eee8?style=flat-square&labelColor=0b0606)

[Intro video](vid/Metex-intro.mp4) · [Quick start](#quick-start) · [API](#api) · [How it works](#how-it-works) · [Notes](#notes--limits)

</div>

---

## What it is

Metex is a small matrix library written to be **read**, not just used. Every operation is a few plain loops over a flat array of floats, so you can see exactly what each call costs and where every number lives in memory. It's the base layer I build my neural-network projects on.

- **No hidden memory:** a `Mat` never allocates. You decide where the data lives: on the stack, in a static buffer or on the heap.
- **Pass by value:** a `Mat` is three fields (rows, cols, pointer). Copying one is free, and every copy shares the same data.
- **No dependencies:** only the C standard library. No `-lm`, no build system required.
- **Strict C11 clean:** compiles with `-std=c11 -Wall -Wextra -pedantic` without warnings.

## Install

There's nothing to install system-wide. Copy two files into your project:

```
your-project/
├── mat/
│   ├── mat.h
│   └── mat.c
└── main.c
```

Then compile `mat.c` with your code:

```sh
cc -Wall -Wextra -O3 -I. main.c mat/mat.c -o main
```

## Quick start

```c
#include "mat/mat.h"

int main(void) {
  float a_data[2 * 3] = {1, 2, 3,
                         4, 5, 6};
  float b_data[3 * 2] = {1, 0,
                         0, 1,
                         1, 1};
  float c_data[2 * 2];

  Mat a = {2, 3, a_data};
  Mat b = {3, 2, b_data};
  Mat c = {2, 2, c_data};

  mat_mul(c, a, b);   // c = a × b
  mat_print(c);
  return 0;
}
```

```
   4.00   5.00
  10.00  11.00
```

## The `Mat` type

```c
typedef struct {
  uint32_t rows, cols;
  float *data;          // rows * cols floats, row by row
} Mat;
```

Data is stored **row-major** in one flat array. Element `(i, j)` lives at:

```c
m.data[i * m.cols + j]
```

```
 (0,0) (0,1) (0,2) (0,3)        index:  0  1  2  3
 (1,0) (1,1) (1,2) (1,3)   →            4  5  6  7
 (2,0) (2,1) (2,2) (2,3)                8  9 10 11
```

Because a `Mat` doesn't own its memory, you point it at storage you control:

```c
float buf[3 * 4];                         // stack
Mat m = {3, 4, buf};

float *heap = malloc(rows * cols * sizeof *heap);   // heap: you free it
Mat big = {rows, cols, heap};
```

## API

| Function | What it does |
|---|---|
| [`mat_set(dst, val)`](#mat_set) | Set every element to `val` |
| [`mat_cpy(dst, src)`](#mat_cpy) | Copy `src` into the top-left corner of `dst` |
| [`mat_gen(dst, f)`](#mat_gen) | Fill `dst` by calling `f()` once per element |
| [`mat_fun(dst, src, f)`](#mat_fun) | `dst = f(src)`, element by element |
| [`mat_mul(dst, a, b)`](#mat_mul) | Matrix product `dst = a × b` |
| [`mat_print(m)`](#mat_print) | Print `m` row by row |

Every function takes matrices **by value**, but they all share the caller's data, so writes to `dst` are visible to the caller.

### `mat_set`
```c
void mat_set(Mat dst, float val);
```
Sets every element of `dst` to `val`.
```c
mat_set(m, 0.0f);   // zero a matrix
```

### `mat_cpy`
```c
void mat_cpy(Mat dst, Mat src);
```
Copies `src` into the **top-left corner** of `dst`. `dst` may be larger, and everything outside the copied block is left untouched. Asserts `dst.rows >= src.rows` and `dst.cols >= src.cols`.
```c
mat_set(m, 0.0f);   // m is 4 x 4
mat_cpy(m, c);      // c (2 x 2) lands in the top-left, the rest stays 0
```

### `mat_gen`
```c
void mat_gen(Mat dst, float f(void));
```
Fills `dst` by calling the generator `f()` once per element, in memory order. Useful for random initialisation.
```c
static float rand01(void) { return (float)rand() / RAND_MAX; }
mat_gen(m, rand01);
```

### `mat_fun`
```c
void mat_fun(Mat dst, Mat src, float f(float));
```
Applies `f` to each element of `src` and writes the result to the same position in `dst`. Like `mat_cpy`, it writes into the top-left of a possibly larger `dst`. Running it in place (`dst` = `src`) is fine. Asserts `dst.rows >= src.rows` and `dst.cols >= src.cols`.
```c
static float half(float x) { return x * 0.5f; }
mat_fun(c, c, half);   // halve every element, in place
```

### `mat_mul`
```c
void mat_mul(Mat dst, Mat a, Mat b);
```
Computes `dst = a × b`. `dst` is zeroed first, then accumulated.
**Shapes are not checked:** `a.cols` must equal `b.rows`, and `dst` must be `a.rows × b.cols`. `dst` must not share memory with `a` or `b`.
```c
mat_mul(c, a, b);   // (2 x 3) × (3 x 2) → 2 x 2
```

### `mat_print`
```c
void mat_print(Mat m);
```
Prints `m` to stdout, one row per line, each value as `%6.2f`.

## How it works

`mat_mul` uses the loop order **i → k → j** instead of the textbook i → j → k:

```c
for (size_t i = 0; i < dst.rows; ++i)
  for (size_t k = 0; k < a.cols; ++k)
    for (size_t j = 0; j < dst.cols; ++j)
      dst.data[i * dst.cols + j] += a.data[i * a.cols + k] * b.data[k * b.cols + j];
```

With `j` innermost, the loop walks along a **row** of `b` and a **row** of `dst`, which sit next to each other in memory, while `a[i][k]` stays fixed. That's friendlier to the CPU cache and easier for the compiler to vectorise than striding down the columns of `b`.

## Notes & limits

- **`mat_mul` trusts you:** there are no shape checks, and `dst` must not alias `a` or `b` (it's zeroed before the inputs are read).
- **`mat_cpy` and `mat_fun` check sizes with `assert`.** Those checks disappear when you compile with `-DNDEBUG`.
- **Memory is yours:** stack-backed matrices die at the end of their block, so don't return them from a function. Use a static or heap buffer for anything long-lived.
- **Dimensions are `uint32_t`.**

## File structure

```
mat/
├── mat.h   ← the Mat type + 6 declarations
└── mat.c   ← the implementations (~60 lines)
vid/
├── Metex-intro.mp4
└── poster.png
```

---

<div align="center">
<sub>Built by Alok · the foundation for my neural-network work</sub>
</div>
