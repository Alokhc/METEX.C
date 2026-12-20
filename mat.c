#include "mat.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>

Mat mat_new(uint32_t rows, uint32_t cols, float *data) {
  Mat m = {
      .rows = rows, .cols = cols, .rowstr = cols, .colstr = 1, .data = data};
  return m;
}

// function to subtract the matrix
void mat_sub(Mat m, Mat a, Mat b) {
  for (int i = 0; i < m.rows; ++i) {
    for (int j = 0; j < m.cols; ++j) {
      m.data[i * m.cols + j] = a.data[i * a.cols + j] - b.data[i * b.cols + j];
    }
  }
}

Mat mat_tran(Mat m) {
  uint32_t rows = m.rows;
  m.rows = m.cols;
  m.cols = rows;

  uint32_t rst = m.rowstr;
  m.rowstr = m.colstr;
  m.colstr = rst;

  return m;
}

void mat_app_fun(Mat fin, Mat src, float (*f)(float)) {

  for (size_t i = 0; i < src.rows; ++i) {
    for (size_t j = 0; j < src.cols; ++j) {
      fin.data[i * fin.cols + j] = f(src.data[i * src.cols + j]);
    }
  }
}

void mat_cpy(Mat a, Mat b) {
  for (size_t i = 0; i < a.rows; ++i) {
    for (size_t j = 0; j < a.cols; ++j) {
      a.data[i * a.cols + j] = b.data[i * b.cols + j];
    }
  }
}

void mat_set(Mat m, float val) {
  for (size_t i = 0; i < m.rows * m.cols; ++i) {
    m.data[i] = val;
  }
}

void mat_fun(Mat m, float f(void)) {
  for (size_t i = 0; i < m.rows * m.cols; ++i) {
    m.data[i] = f();
  }
}

void mat_mul(Mat c, Mat a, Mat b) {
  memset(c.data, 0, c.rows * c.cols * sizeof *c.data);

  for (size_t i = 0; i < c.rows; ++i) {
    for (size_t k = 0; k < a.cols; ++k) {
      for (size_t j = 0; j < c.cols; ++j) {
        c.data[i * c.cols + j * c.colstr] +=
            a.data[i * a.rowstr + k * a.colstr] *
            b.data[k * b.rowstr + j * b.colstr];
      }
    }
  }
}

void mat_print(Mat m) {
  for (size_t i = 0; i < m.rows; ++i) {
    for (size_t j = 0; j < m.cols; ++j) {
      printf(" %6.2f", m.data[i * m.cols + j]);
    }
    printf("\n");
  }
}
