#include "RelationAnalyzer.h"

#include <math.h>

/* Classification is already exact before evaluating either coordinate.
   Work in hundredths until the last division, even for very distant roots. */
static void point(Point *out, const Parabola *p, double t)
{
    double offset = t - p->h;
    out->x = t / 100.0;
    out->y = (p->a*offset*offset + 10000*p->k) / 1000000.0;
}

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
        if (!b) {
            out->kind = c ? DISJOINT : COINCIDENT;
            return;
        }
        out->kind = ONE_POINT;
        out->count = 1;
        point(out->point, p, -(double)c / (2*b));
        return;
    }
    out->delta = (int64_t)b*b - a*c;
    if (out->delta < 0) {
        out->kind = DISJOINT;
    } else if (!out->delta) {
        out->kind = ONE_POINT;
        out->count = 1;
        point(out->point, p, -(double)b / a);
    } else {
        /* Avoid subtracting nearly equal numbers. Use t1*t2 = c/a. */
        double root = sqrt((double)out->delta);
        double u = b < 0 ? -b + root : -b - root;
        double t1 = u/a, t2 = (double)c/u;
        out->kind = TWO_POINTS;
        out->count = 2;
        point(out->point, p, t1 < t2 ? t1 : t2);
        point(out->point+1, p, t1 < t2 ? t2 : t1);
    }
}
