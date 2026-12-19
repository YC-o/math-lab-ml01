#include "RelationAnalyzer.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

/* Independent discriminant identity in vertex form. */
static Relation check(Functions f)
{
    Parabola p = f.curve[0], q = f.curve[1];
    int a = p.a-q.a, h = p.h-q.h, k = p.k-q.k, i;
    int64_t d = (int64_t)p.a*q.a*h*h - (int64_t)10000*a*k;
    Relation r;
    RelationKind expected;
    if (a) expected = d < 0 ? DISJOINT : d == 0 ? ONE_POINT : TWO_POINTS;
    else expected = p.a && h ? ONE_POINT : k ? DISJOINT : COINCIDENT;
    Relation_Analyze(&f,&r);
    assert(r.kind == expected && r.count == (expected == COINCIDENT ? 0 : (int)expected));
    assert(r.delta == (a ? d : 0));
    if (r.count == 2) assert(r.point[0].x < r.point[1].x);
    for (i = 0; i < r.count; ++i) {
        double x = r.point[i].x, y = r.point[i].y;
        double v = x - p.h/100.0, w = x - q.h/100.0;
        double tol = 1e-9 + fabs(y)*1e-12;
        assert(fabs(p.a*v*v/100 + p.k/100.0 - y) <= tol);
        assert(fabs(q.a*w*w/100 + q.k/100.0 - y) <= tol);
    }
    return r;
}

static int sample(void)
{
    static uint32_t state = 73;
    state = 1664525u*state + 1013904223u;
    return (int)((state >> 8)%1999) - 999;
}

void test_relation(void)
{
    static const Functions cases[] = {
        {{{100,0,0},{100,0,0}}}, {{{0,999,1},{0,-999,1}}},
        {{{0,999,1},{0,-999,0}}}, {{{100,0,0},{100,200,0}}},
        {{{100,0,0},{-100,0,200}}}, {{{0,42,100},{100,0,0}}},
        {{{100,0,0},{0,0,0}}}, {{{100,0,0},{0,0,-1}}},
        {{{2,0,0},{1,0,1}}}, {{{2,999,-999},{1,999,999}}},
        {{{2,-999,0},{1,-999,22}}}, {{{1,0,0},{-1,1,0}}},
        {{{439,49,473},{359,0,0}}}, {{{1,0,999},{1,1,-999}}},
        {{{999,-999,-999},{998,999,999}}}, {{{999,-999,999},{-999,999,-999}}},
        {{{999,0,0},{-999,0,1}}}, {{{100,0,0},{100,0,1}}}
    };
    unsigned i;
    Relation r;
    for (i = 0; i < sizeof cases/sizeof cases[0]; ++i) check(cases[i]);
    r = check(cases[4]);
    assert(r.point[0].x == -1 && r.point[1].x == 1 && r.point[0].y == 1);
    r = check(cases[11]);
    assert(r.delta == -1);
    r = check(cases[12]);
    assert(r.delta == 1);
    r = check(cases[13]);
    assert(fabs(r.point[0].x + 99899.995) < 1e-9);
    for (i = 0; i < 200000; ++i) {
        Functions f = {{{sample(),sample(),sample()},{sample(),sample(),sample()}}};
        if (i%4 == 0) f.curve[1].a = f.curve[0].a;
        if (i%7 == 0) f.curve[0].a = 0;
        if (i%9 == 0) f.curve[1].h = f.curve[0].h;
        check(f);
    }
    puts("relation: exact classification and both coordinate residuals OK");
}
