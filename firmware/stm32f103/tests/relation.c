#include "RelationAnalyzer.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static void check_point(const Functions *f, const Point *p, double x)
{
    double y = (x*f->k + f->m)/100.0;
    assert(fabs(p->x / (double)POINT_UNIT - x) < 0.000009);
    assert(fabs(p->y / (double)POINT_UNIT - y) < 0.0001);
}

static void compare(Functions f)
{
    double a = f.a, b = f.b - f.k, c = f.c - f.m;
    double d = b*b - 4*a*c;
    Relation r;
    Relation_Analyze(&f, &r);
    if (!a) {
        assert(r.delta == 0);
        if (b) {
            assert(r.kind == LINE_CROSS && r.count == 1);
            check_point(&f, r.point, -c/b);
        } else {
            assert(r.count == 0 && r.kind == (c ? PARALLEL : COINCIDENT));
        }
    } else {
        assert(r.delta == d);
        if (d < 0) {
            assert(r.kind == DISJOINT && r.count == 0);
        } else if (d == 0) {
            assert(r.kind == TANGENT && r.count == 1);
            check_point(&f, r.point, -b/(2*a));
        } else {
            double center = -b/(2*a), offset = sqrt(d)/(2*fabs(a));
            assert(r.kind == TWO_POINTS && r.count == 2 && r.point[0].x < r.point[1].x);
            check_point(&f, &r.point[0], center-offset);
            check_point(&f, &r.point[1], center+offset);
        }
    }
}

static int sample(void)
{
    static unsigned state = 314159u;
    state = state*1664525u + 1013904223u;
    return (int)((state >> 8) % 1999) - 999;
}

void test_relation(void)
{
    static const Functions cases[] = {
        {100,0,0,100,0}, {100,0,25,100,0}, {100,0,26,100,0},
        {0,100,0,100,0}, {0,100,-1,100,0}, {0,-100,-1,100,0},
        {0,0,999,0,999}, {0,0,-999,0,999}, {0,0,1,10,100},
        {0,-998,999,-999,-999}, {1,999,999,-999,-999},
        /* Reduced (a,b-k,c-m): D=1, negative a, disparate roots,
           fractional double root, maximum D, negative linear term. */
        {999,999,998,-998,0}, {-1,1,2,0,0}, {1,999,1,-999,0},
        {4,4,1,0,0}, {999,999,-999,-999,999}, {1,-3,-10,0,0},
        {-999,999,-999,999,999}, {-999,-999,999,999,-999}
    };
    unsigned i;
    for (i = 0; i < sizeof(cases)/sizeof(cases[0]); ++i) compare(cases[i]);
    for (i = 0; i < 50000; ++i) {
        Functions f;
        f.a = i%5 == 0 ? 0 : sample();
        f.b = sample();
        f.c = sample();
        f.k = i%7 == 0 ? f.b : sample();
        f.m = i%11 == 0 ? f.c : sample();
        compare(f);
    }
    puts("relations: explicit cases and 50000 double reference comparisons OK");
}
