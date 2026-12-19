#ifndef ML01_MATH_H
#define ML01_MATH_H
#include <stdint.h>
/* Evaluate at x = n/d, return y * 100 * d^2. Plot bounds:
   |n| <= 129, d = 24, coefficients in [-999,999]. */
int32_t Math_Eval(int a, int b, int c, int n, int d);
#endif
