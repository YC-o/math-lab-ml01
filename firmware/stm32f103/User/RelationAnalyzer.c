#include "RelationAnalyzer.h"

/* Floor square root, two input bits per iteration. */
static uint32_t isqrt64(uint64_t value)
{
    uint64_t bit = (uint64_t)1 << 62;
    uint64_t root = 0;
    while (bit) {
        if (value >= root + bit) {
            value -= root + bit;
            root = (root >> 1) + bit;
        } else {
            root >>= 1;
        }
        bit >>= 2;
    }
    return (uint32_t)root;
}

/* Nearest signed quotient, ties away from zero. */
static int32_t rounded(int64_t n, int d)
{
    if (d < 0) { d = -d; n = -n; }
    return (int32_t)((n + (n < 0 ? -d/2 : d/2)) / d);
}

void Relation_Analyze(const Functions *f, Relation *out)
{
    int a = f->a, b = f->b - f->k, c = f->c - f->m;
    int i;
    out->count = 0;
    out->delta = 0;
    if (!a) {
        if (!b) {
            out->kind = c ? PARALLEL : COINCIDENT;
            return;
        }
        out->kind = LINE_CROSS;
        out->count = 1;
        out->point[0].x = rounded(-(int64_t)c * POINT_UNIT, b);
    } else {
        /* |b|,|c| <= 1998. D <= 11,976,012 < 2^24, so D << 40
           fits uint64_t. Keep four guard bits before rounding x. */
        int64_t center = -(int64_t)b * POINT_UNIT * 16;
        out->delta = b*b - 4*a*c;
        if (out->delta < 0) {
            out->kind = DISJOINT;
            return;
        }
        if (out->delta == 0) {
            out->kind = TANGENT;
            out->count = 1;
            out->point[0].x = rounded(center, 32*a);
        } else {
            int64_t offset = isqrt64((uint64_t)out->delta << 40);
            if (a < 0) offset = -offset;
            out->kind = TWO_POINTS;
            out->count = 2;
            out->point[0].x = rounded(center - offset, 32*a);
            out->point[1].x = rounded(center + offset, 32*a);
        }
    }
    /* Cauchy bound |x| <= 1999, so |kx+m| <= 19980.
       Use the line to avoid squaring a distant root. */
    for (i = 0; i < out->count; ++i) {
        int64_t v = (int64_t)f->k * out->point[i].x + (int64_t)f->m * POINT_UNIT;
        out->point[i].y = rounded(v, 100);
    }
}
