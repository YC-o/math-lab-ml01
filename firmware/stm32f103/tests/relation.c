#include "RelationAnalyzer.h"
#include "MathEngine.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

#define LINE(m,b) {LINEAR,{m,b,0},0,1,SOLID}
#define QUAD(a,h,k) {QUADRATIC,{a,h,k},0,1,SOLID}
#define INV(c) {INVERSE,{c,0,0},0,1,SOLID}

static void residual(const Function *p, Point pt)
{
    double x = pt.x, y;
    const int *v = p->value;
    if (p->type == INVERSE) {
        assert(x != 0);
        y = v[0]/100.0/x;
    } else if (p->type == LINEAR) y = v[0]/100.0*x + v[1]/100.0;
    else {
        double dx = x-v[1]/100.0;
        y = v[0]/100.0*dx*dx + v[2]/100.0;
    }
    assert(fabs(y-pt.y) <= 1e-9 + fabs(y)*1e-12);
}

static Relation check(Function p, Function q, int expected)
{
    Relation r, rev;
    int i;
    Relation_Analyze(&p,&q,&r);
    Relation_Analyze(&q,&p,&rev);
    assert((int)r.kind == expected && rev.kind == r.kind);
    assert(r.count == (expected <= 3 ? expected : 0) && rev.count == r.count);
    for (i = 0; i < r.count; ++i) {
        if (i) assert(r.point[i-1].x < r.point[i].x);
        assert(fabs(r.point[i].x-rev.point[i].x) < 1e-9);
        residual(&p,r.point[i]);
        residual(&q,r.point[i]);
        residual(&p,rev.point[i]);
        residual(&q,rev.point[i]);
    }
    return r;
}

static int sample(void)
{
    static uint32_t state = 73;
    state = 1664525u*state + 1013904223u;
    return (int)((state >> 8)%1999) - 999;
}

/* Python supplies classifications from its unbounded-integer oracle. */
void oracle(void)
{
    int kind, pt, qt, cases = 0;
    Function p = LINE(0,0), q = LINE(0,0);
    while (scanf("%d%d%d%d%d%d%d%d%d",&pt,p.value,p.value+1,p.value+2,
                 &qt,q.value,q.value+1,q.value+2,&kind) == 9) {
        p.type = (FunctionType)pt;
        q.type = (FunctionType)qt;
        check(p,q,kind);
        ++cases;
    }
    printf("%d\n",cases);
}

void test_relation(void)
{
    static const struct { Function p, q; int kind; } cases[] = {
        {QUAD(100,0,0),QUAD(100,0,0),4}, {QUAD(0,999,1),QUAD(0,-999,1),4},
        {QUAD(0,999,1),QUAD(0,-999,0),0}, {QUAD(100,0,0),QUAD(100,200,0),1},
        {QUAD(100,0,0),QUAD(-100,0,200),2}, {QUAD(0,42,100),QUAD(100,0,0),2},
        {QUAD(100,0,0),QUAD(0,0,0),1}, {QUAD(100,0,0),QUAD(0,0,-1),0},
        {QUAD(2,0,0),QUAD(1,0,1),2}, {QUAD(2,999,-999),QUAD(1,999,999),2},
        {QUAD(2,-999,0),QUAD(1,-999,22),2}, {QUAD(1,0,0),QUAD(-1,1,0),0},
        {QUAD(439,49,473),QUAD(359,0,0),2}, {QUAD(1,0,999),QUAD(1,1,-999),1},
        {QUAD(999,-999,-999),QUAD(998,999,999),2}, {QUAD(999,-999,999),QUAD(-999,999,-999),0},
        {QUAD(999,0,0),QUAD(-999,0,1),2}, {QUAD(100,0,0),QUAD(100,0,1),0},
        {LINE(100,0),LINE(100,0),4}, {LINE(100,0),LINE(100,1),0},
        {LINE(100,0),LINE(-100,0),1}, {LINE(100,0),QUAD(100,0,0),2},
        {LINE(0,0),QUAD(0,77,0),4}, {LINE(100,0),QUAD(100,0,25),1},
        {LINE(100,0),INV(100),2}, {LINE(100,0),INV(-100),0},
        {LINE(100,-200),INV(-100),1}, {LINE(0,1),INV(999),1},
        {INV(0),LINE(0,0),5}, {INV(0),LINE(100,0),0}, {INV(0),LINE(100,1),1},
        {INV(0),INV(0),4}, {INV(1),INV(-1),0}, {INV(123),INV(123),4},
        {QUAD(0,10,-100),INV(200),1}, {QUAD(0,10,0),INV(0),5},
        {QUAD(100,0,-300),INV(100),3}, {QUAD(100,0,-300),INV(200),2},
        {QUAD(100,0,-300),INV(201),1}, {QUAD(100,0,0),INV(0),0},
        {QUAD(100,100,-100),INV(0),1}, {QUAD(100,150,75),INV(100),1},
        {QUAD(100,200,100),INV(200),2}, {QUAD(100,200,-100),INV(0),2}
    };
    unsigned i;
    for (i = 0; i < sizeof cases/sizeof cases[0]; ++i) {
        Relation r = check(cases[i].p,cases[i].q,cases[i].kind);
        if (i == 4) assert(r.point[0].x == -1 && r.point[1].x == 1 && r.point[0].y == 1);
        if (i == 13) assert(fabs(r.point[0].x+99899.995) < 1e-9);
        if (i >= 41) assert(r.point[0].x == 1);
        if (i >= 42) assert(r.point[1].x == i-40);
    }
    for (i = 0; i < 200000; ++i) {
        Function p = QUAD(sample(),sample(),sample());
        Function q = QUAD(sample(),sample(),sample());
        int a, h, k, expected;
        int64_t d;
        if (i%4 == 0) q.value[0] = p.value[0];
        if (i%7 == 0) p.value[0] = 0;
        if (i%9 == 0) q.value[1] = p.value[1];
        a = p.value[0]-q.value[0];
        h = p.value[1]-q.value[1];
        k = p.value[2]-q.value[2];
        d = (int64_t)p.value[0]*q.value[0]*h*h - (int64_t)10000*a*k;
        if (a) expected = d < 0 ? 0 : d == 0 ? 1 : 2;
        else expected = p.value[0] && h ? 1 : k ? 0 : 4;
        check(p,q,expected);
    }
    puts("44 fixed cases and 200000 parabola pairs, both orders: OK");
}
