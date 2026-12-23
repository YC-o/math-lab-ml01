#include "FunctionManager.h"

const FunctionSpec specs[TYPE_COUNT] = {
    {"LINEAR", "kb", 2}, {"QUADRATIC", "ahk", 3}, {"INVERSE", "c", 1}
};

void Functions_Create(Functions *f, int count, const FunctionType types[])
{
    int i;
    f->count = count;
    for (i = 0; i < count; ++i) {
        Function *p = &f->curve[i];
        p->type = types[i];
        p->style = (Style)i;
        p->visible = 1;
        p->slot = 0;
        p->value[0] = 100;
        p->value[1] = p->value[2] = 0;
    }
}

int Function_Adjust(Function *p, int delta)
{
    int *value = &p->value[p->slot], old = *value;
    if (delta > COEFF_LIMIT - old) *value = COEFF_LIMIT;
    else if (delta < -COEFF_LIMIT - old) *value = -COEFF_LIMIT;
    else *value += delta;
    return old != *value;
}

void Function_Select(Function *p, int direction)
{
    int n = specs[p->type].count;
    p->slot = (p->slot + n + direction) % n;
}

int Function_Ink(Style style, int position)
{
    if (style == DASH) return position%7 < 4;
    if (style == DOT) return position%3 == 0;
    return 1;
}
