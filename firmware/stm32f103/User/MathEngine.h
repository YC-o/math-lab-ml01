#ifndef ML01_MATH_H
#define ML01_MATH_H
#include "FunctionManager.h"
#include <stdint.h>
/* x = n/24, |n| <= 129. Return y scaled by 36,000,000. */
int64_t Math_Eval(const Parabola *p, int n);
#endif
