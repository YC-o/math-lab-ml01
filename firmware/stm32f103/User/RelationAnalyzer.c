#include "RelationAnalyzer.h"

void Relation_Analyze(const Functions *f, Relation *out)
{
    const Parabola *p = &f->curve[F1], *q = &f->curve[F2];
    /* t = 100*x. Solve a*t*t + 2*b*t + c = 0. */
    int a = p->a - q->a;
    int b = q->a*q->h - p->a*p->h;
    int64_t c = (int64_t)p->a*p->h*p->h - (int64_t)q->a*q->h*q->h
                + 10000*(p->k-q->k);
    out->count = 0;
    out->delta = 0;
    if (!a) {
        out->kind = b ? ONE_POINT : c ? DISJOINT : COINCIDENT;
    } else {
        out->delta = (int64_t)b*b - a*c;
        out->kind = out->delta < 0 ? DISJOINT : out->delta ? TWO_POINTS : ONE_POINT;
    }
}
