#ifndef _MAT_H
#define _MAT_H

#include <stdint.h>

typedef struct {
  uint32_t rows, cols;
  uint32_t rowstr, colstr;
  float *data;
} Mat;

// macro for making matrix
Mat mat_new(uint32_t rows, uint32_t cols, float *data);

Mat mat_tran(Mat m);
void mat_sub(Mat m, Mat a, Mat b);
void mat_app_fun(Mat fin, Mat src, float f(float));
void mat_cpy(Mat a, Mat b);
void mat_set(Mat m, float val);
void mat_fun(Mat m, float f(void));
void mat_mul(Mat c, Mat a, Mat b);
void mat_print(Mat m);

#endif // _MAT_H
