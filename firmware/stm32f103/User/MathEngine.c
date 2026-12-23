#include "MathEngine.h"
#include <stdint.h>

int Math_Defined(const Function *p, double x)
{
    return p->type != INVERSE || x != 0;
}

int Math_Eval(const Function *p, double x, double *y)
{
    const int *v = p->value;
    if (!Math_Defined(p, x)) return 0;
    if (p->type == INVERSE) *y = v[0]/100.0/x;
    else if (p->type == LINEAR) *y = (v[0]*x + v[1])/100.0;
    else {
        double t = 100*x - v[1];
        *y = (v[0]*t*t + 10000*v[2])/1000000.0;
    }
    return 1;
}

int Math_Sample(const Function *p, int n, int *height)
{
    const int *v = p->value;
    int num, den;
    if (p->type == QUADRATIC) {
        int u = 25*n - 6*v[1]; /* 600*(x-h), |u| <= 9219 */
        int64_t y = (int64_t)v[0]*(u*u) + 360000*v[2];
        *height = (int)((y + (y < 0 ? -1500000 : 1500000))/3000000);
        return 1;
    }
    if (p->type == INVERSE) {
        if (!n) return 0;
        num = n < 0 ? -72*v[0] : 72*v[0];
        den = n < 0 ? -25*n : 25*n;
    } else {
        num = v[0]*n + 24*v[1];
        den = 200;
    }
    *height = (num + (num < 0 ? -den/2 : den/2))/den;
    return 1;
}
