#ifndef ML01_MATH_H
#define ML01_MATH_H
#include "FunctionManager.h"
int Math_Defined(const Function *p, double x);
int Math_Eval(const Function *p, double x, double *y);
/* x = n/24, |n| <= 129. Output rounded 12*y in pixels. */
int Math_Sample(const Function *p, int n, int *height);
#endif
