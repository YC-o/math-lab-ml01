#include "MathEngine.h"

int32_t Math_Eval(int a, int b, int c, int n, int d)
{
    /* |result| <= 999 * (129^2 + 129*24 + 24^2) < 21 million. */
    return (a * n + b * d) * n + c * d * d;
}
