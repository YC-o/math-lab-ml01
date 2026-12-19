#include "FunctionManager.h"

void Functions_Init(Functions *f)
{
    int i;
    for (i = 0; i < FUNCTION_COUNT; ++i) {
        f->curve[i].a = 100;
        f->curve[i].h = f->curve[i].k = 0;
    }
}

void Functions_Adjust(Functions *f, int selected, int slot, int delta)
{
    Parabola *p;
    int *v;
    if ((unsigned)selected >= FUNCTION_COUNT || (unsigned)slot >= PARAM_COUNT) return;
    p = &f->curve[selected];
    v = slot == 0 ? &p->a : slot == 1 ? &p->h : &p->k;
    if (delta > COEFF_LIMIT - *v) *v = COEFF_LIMIT;
    else if (delta < -COEFF_LIMIT - *v) *v = -COEFF_LIMIT;
    else *v += delta;
}
