#include "RelationAnalyzer.h"
#include "MathEngine.h"
#include <math.h>

/* t = 100*x. A polynomial represents 10^6*y = a*t^2 + b*t + c. */
typedef struct { int a, b, c; } Poly;

static Poly expand(const Function *p)
{
    const int *v = p->value;
    Poly r;
    if (p->type == LINEAR) {
        r.a = 0;
        r.b = 100*v[0];
        r.c = 10000*v[1];
    } else {
        r.a = v[0];
        r.b = -2*v[0]*v[1];
        r.c = v[0]*v[1]*v[1] + 10000*v[2];
    }
    return r;
}

/* Append in sorted order. An inverse operand always supplies the domain. */
static void append(Relation *r, const Function *p, double t)
{
    Point pt;
    int pos = r->count;
    pt.x = t/100.0;
    if (!Math_Eval(p, pt.x, &pt.y)) return;
    while (pos && r->point[pos-1].x > pt.x) {
        r->point[pos] = r->point[pos-1];
        --pos;
    }
    r->point[pos] = pt;
    r->kind = (RelationKind)++r->count;
}

static void quadratic(Relation *r, const Function *p, int a, int b, int c)
{
    int64_t delta;
    if (!a) {
        if (b) append(r, p, -(double)c/b);
        else if (!c) r->kind = p->type == INVERSE ? PUNCTURED : COINCIDENT;
        return;
    }
    delta = (int64_t)b*b - (int64_t)4*a*c;
    if (!delta) append(r, p, -(double)b/(2*a));
    if (delta > 0) {
        double root = sqrt((double)delta);
        double u = -0.5*(b + (b < 0 ? -root : root));
        append(r, p, u/a);
        append(r, p, c/u);
    }
}

/* Discriminant / (10000*a), for a*t*(t-h)^2 + 10000*k*t - 10^6*c.
   Split products at 2^30 before multiplying. The signed low sum fits
   in 64 bits. Normalize by truncation, then take the sign exactly. */
static int cubic_sign(int a, int h, int k, int c)
{
    const int64_t base = (int64_t)1 << 30;
    int v = a*h*h + 10000*k;
    int w = v + 80000*k;
    int64_t x = (int64_t)-4*k*v;
    int64_t y = (int64_t)400*a*h*c;
    int64_t z = (int64_t)-2700000000LL*a*c*c;
    int64_t high = (x/base)*v + (y/base)*w + z/base;
    int64_t low = (x%base)*v + (y%base)*w + z%base;
    high += low/base;
    low %= base;
    if (high) return high > 0 ? 1 : -1;
    return (low > 0) - (low < 0);
}

/* For a != 0 and c != 0, every root satisfies |t| < 8192.
   Opposite signs at the ends isolate one simple root. */
static double isolate(const int *v, int d, double lo, double hi, int increasing)
{
    int i;
    for (i = 0; i < 64; ++i) {
        double t = (lo+hi)*0.5;
        double u = t-v[1];
        double y = (v[0]*u*u + 10000*v[2])*t - d;
        if (y == 0 || t == lo || t == hi) return t;
        if ((y < 0) == increasing) lo = t;
        else hi = t;
    }
    return (lo+hi)*0.5;
}

static void cubic(Relation *r, const Function *inv, const int *v)
{
    int a = v[0], h = v[1], k = v[2], c = inv->value[0];
    int d = 1000000*c;
    int sign = cubic_sign(a,h,k,c);
    int turning = a*h*h - 30000*k;
    if (!sign) {
        if (!turning) append(r, inv, 2.0*h/3);
        else {
            /* (9AD-BC)/(2(B^2-3AC)), then use the product of roots. */
            double t = (2.0*h*(a*h*h+10000*k) - 9.0*d)/(2.0*turning);
            append(r, inv, t);
            append(r, inv, d/(a*t*t));
        }
    } else if ((sign > 0) == (a > 0)) {
        double gap = sqrt((double)turning/a);
        double l = (2*h-gap)/3, u = (2*h+gap)/3;
        append(r, inv, isolate(v,d,-8192,l,a > 0));
        append(r, inv, isolate(v,d,l,u,a < 0));
        append(r, inv, isolate(v,d,u,8192,a > 0));
    } else {
        append(r, inv, isolate(v,d,-8192,8192,a > 0));
    }
}

void Relation_Analyze(const Function *p, const Function *q, Relation *out)
{
    out->kind = DISJOINT;
    out->count = 0;
    if (p->type != INVERSE && q->type != INVERSE) {
        Poly f = expand(p), g = expand(q);
        quadratic(out,p,f.a-g.a,f.b-g.b,f.c-g.c);
    } else if (p->type == INVERSE && q->type == INVERSE) {
        if (p->value[0] == q->value[0]) out->kind = COINCIDENT;
    } else {
        const Function *inv = p->type == INVERSE ? p : q;
        const Function *other = inv == p ? q : p;
        int c = inv->value[0];
        Poly f = expand(other);
        if (!c) quadratic(out,inv,f.a,f.b,f.c);
        else if (!f.a) quadratic(out,inv,f.b,f.c,-1000000*c);
        else cubic(out,inv,other->value);
    }
}
