#ifndef ML01_MATH_H
#define ML01_MATH_H
#include <stdint.h>
/* Result in hundredths of y times the square of the x denominator.
   |a100| <= 999; |numerator| <= 129. */
int32_t Math_Quadratic(int a100, int numerator);
#endif
