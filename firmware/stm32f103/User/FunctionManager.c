#include "FunctionManager.h"

void Functions_Init(Functions *f)
{
    f->a = f->k = 100;
    f->b = f->c = f->m = 0;
}

int Functions_Slots(int selected)
{
    return selected == QUADRATIC ? 3 : selected == LINE ? 2 : 0;
}

/* Software mapping for zero-based knob slots. An absent knob does nothing. */
void Functions_Adjust(Functions *f, int selected, int slot, int delta)
{
    int *v;
    if (slot < 0 || slot >= Functions_Slots(selected)) return;
    if (selected == QUADRATIC)
        v = slot == 0 ? &f->a : slot == 1 ? &f->b : &f->c;
    else
        v = slot == 0 ? &f->k : &f->m;
    if (delta > COEFF_LIMIT - *v) *v = COEFF_LIMIT;
    else if (delta < -COEFF_LIMIT - *v) *v = -COEFF_LIMIT;
    else *v += delta;
}
