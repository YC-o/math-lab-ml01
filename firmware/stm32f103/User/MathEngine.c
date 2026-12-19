#include "MathEngine.h"

int64_t Math_Eval(const Parabola *p, int n)
{
    int u = 25*n - 6*p->h; /* 600*(x-h), |u| <= 9219 */
    return (int64_t)p->a * (u*u) + 360000*p->k;
}
