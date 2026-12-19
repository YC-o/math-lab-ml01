#include "RelationAnalyzer.h"
#include <assert.h>
#include <stdio.h>

void test_relation(void)
{
    Functions f;
    Relation r;
    Functions_Init(&f);
    Relation_Analyze(&f,&r);
    assert(r.kind == COINCIDENT);
    f.curve[F2].k = 1;
    Relation_Analyze(&f,&r);
    assert(r.kind == DISJOINT);
    f.curve[F2].h = 1;
    Relation_Analyze(&f,&r);
    assert(r.kind == ONE_POINT);
    f.curve[F2].a = -100;
    Relation_Analyze(&f,&r);
    assert(r.kind == TWO_POINTS);
    puts("initial classification: OK");
}
