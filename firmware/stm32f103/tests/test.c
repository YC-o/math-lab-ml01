#include "App.h"
#include "Config.h"
#include "Encoder.h"
#include "Graph.h"
#include "Key.h"
#include "MathEngine.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static int pixel(const Screen *s, int x, int y)
{
    return (s->page[y / 8][x] >> (y % 8)) & 1;
}

static int turn(Encoder *e, const char *states)
{
    int result = 0;
    while (*states) {
        assert(result == 0); /* first event must be the last sample */
        result = Encoder_Update(e, (uint8_t)(*states++ - '0'));
    }
    return result;
}

static void test_encoder(void)
{
    Encoder e;
    unsigned i;
    Encoder_Init(&e, 0);
    if (EDGES_PER_CLICK == 4) {
        assert(turn(&e, "0013132320") == ENCODER_SIGN);
        assert(turn(&e, "13102310") == -ENCODER_SIGN);
        assert(turn(&e, "13213201") == ENCODER_SIGN);
        assert(e.invalid == 1);
        Encoder_Init(&e, 3);
        assert(turn(&e, "32013") == ENCODER_SIGN);
        assert(turn(&e, "31023") == -ENCODER_SIGN);
    } else {
        assert(turn(&e, "01013") == ENCODER_SIGN);
        assert(turn(&e, "20") == ENCODER_SIGN);
        assert(turn(&e, "23") == -ENCODER_SIGN);
        assert(turn(&e, "10") == -ENCODER_SIGN);
    }
    for (i = 0; i < 4; i++) {
        static const uint8_t ring[] = {0,1,3,2};
        unsigned j;
        Encoder_Init(&e, ring[i]);
        for (j = 1; j <= 40000; j++) {
            int expected = j % EDGES_PER_CLICK ? 0 : ENCODER_SIGN;
            assert(Encoder_Update(&e, ring[(i+j)%4]) == expected);
            assert(Encoder_Update(&e, ring[(i+j)%4]) == 0);
        }
        assert(e.edges == ENCODER_SIGN * 40000 && !e.invalid);
    }
    puts("encoder: OK");
}

static void test_input(void)
{
    App a;
    Key k = {0};
    Encoder e;
    int j;
    App_Init(&a);
    assert(a.f.a == 100 && App_Step(&a) == 10);
    Encoder_Init(&e, 0);
    for (j = 0; j < EDGES_PER_CLICK; j++) {
        static const uint8_t forward[] = {1,3,2,0};
        App_Input(&a, Encoder_Update(&e, forward[j]) * ENCODER_SIGN);
    }
    assert(a.f.a == 110);
    App_Input(&a, LEFT);
    assert(a.f.a == 100);
    for (j = 0; j < 40; j++) assert(!Key_Sample(&k, j%2 == 0));
    for (j = 0; j < 19; j++) assert(!Key_Sample(&k, 1));
    assert(Key_Sample(&k, 1));
    App_Input(&a, PRESS);
    assert(App_Step(&a) == 1);
    for (j = 0; j < 5000; j++) assert(!Key_Sample(&k, 1));
    App_Input(&a, RIGHT);
    assert(a.f.a == 101);
    for (j = 0; j < 19; j++) assert(!Key_Sample(&k, 0));
    assert(!Key_Sample(&k, 1));
    for (j = 0; j < 20; j++) assert(!Key_Sample(&k, 0));
    for (j = 0; j < 20; j++) if (Key_Sample(&k, 1)) App_Input(&a, PRESS);
    assert(App_Step(&a) == 100);
    App_Input(&a, LEFT);
    assert(a.f.a == 1);
    App_Input(&a, PRESS);
    assert(App_Step(&a) == 10);
    for (j = 0; j < 1100000; j++) App_Input(&a, RIGHT);
    assert(a.f.a == COEFF_LIMIT && a.count == 999999);
    for (j = 0; j < 2100000; j++) App_Input(&a, LEFT);
    assert(a.f.a == -COEFF_LIMIT && a.count == -999999);
    puts("interaction, debounce, limits: OK");
}

static int hold(Key *key, int down, int ms)
{
    int result = NONE;
    while (ms--) {
        int e = Key_Poll(key, down);
        if (e != NONE) { assert(result == NONE); result = e; }
    }
    return result;
}

static void test_controls(void)
{
    Key k = {0};
    App a;
    int i, id, slot;
    App_Init(&a);
    assert(a.relation.kind == TWO_POINTS && a.relation.delta == 10000);
    App_Input(&a, PREV_PARAM);
    for (i = 0; i < 2; ++i) App_Input(&a, RIGHT);
    App_Input(&a, PRESS);
    for (i = 0; i < 5; ++i) App_Input(&a, RIGHT);
    assert(a.relation.kind == TANGENT && a.relation.delta == 0);
    App_Input(&a, RIGHT);
    assert(a.relation.kind == DISJOINT && a.relation.delta == -400);
    App_Init(&a);
    assert(a.f.k == 100 && !a.f.b && !a.f.c && !a.f.m);
    assert(hold(&k, 1, 19) == NONE && hold(&k, 0, 30) == NONE);
    assert(hold(&k, 1, 599) == KEY_DOWN && hold(&k, 0, 20) == PRESS);
    assert(hold(&k, 1, 600) == KEY_DOWN);
    App_Input(&a, hold(&k, 0, 20));
    assert(a.selected == LINE && a.stepIndex == 0);
    assert(hold(&k, 1, 1000) == KEY_DOWN);
    App_Input(&a, Key_Turn(&k, LEFT));
    assert(a.slot[LINE] == 1 && hold(&k, 0, 20) == NONE);
    App_Input(&a, Key_Turn(&k, RIGHT));
    assert(a.f.m == 10 && !a.f.b && a.f.k == 100);
    Functions_Adjust(&a.f, LINE, 2, 100);
    assert(!a.f.c && a.f.m == 10 && a.f.k == 100);
    App_Input(&a, SWITCH_FUNCTION);
    for (i = 0; i < 3; ++i) {
        App_Input(&a, LEFT);
        App_Input(&a, NEXT_PARAM);
    }
    assert(!a.slot[QUADRATIC] && a.f.a == 90 && a.f.b == -10 && a.f.c == -10);
    App_Input(&a, SWITCH_FUNCTION);
    assert(a.slot[LINE] == 1 && a.f.m == 10 && a.f.k == 100);
    for (id = 0; id < 2; ++id) {
        for (slot = 0; slot < Functions_Slots(id); ++slot) {
            int *v[] = {&a.f.a,&a.f.b,&a.f.c,&a.f.k,&a.f.m};
            int *target = v[slot + id*3];
            Functions_Adjust(&a.f, id, slot, INT_MAX);
            assert(*target == COEFF_LIMIT);
            Functions_Adjust(&a.f, id, slot, INT_MIN);
            assert(*target == -COEFF_LIMIT);
        }
    }
    puts("short/long/chord, mapping and independent limits: OK");
}

/* Replay the board checklist through debounce, chord decoding and App. */
static void gesture(App *a, Key *k, int ms, int clicks)
{
    if (ms) assert(hold(k, 1, ms) == KEY_DOWN);
    while (clicks) {
        int dir = clicks > 0 ? RIGHT : LEFT;
        App_Input(a, Key_Turn(k, dir));
        clicks -= dir;
    }
    if (ms) App_Input(a, hold(k, 0, 20));
}

static void test_lesson(void)
{
    App a;
    Key k = {0};
    App_Init(&a);
    gesture(&a,&k,100,-1);
    gesture(&a,&k,0,2);
    gesture(&a,&k,80,0);
    gesture(&a,&k,0,5);
    assert(a.f.c == 25 && a.relation.kind == TANGENT);
    gesture(&a,&k,0,1);
    assert(a.f.c == 26 && a.relation.kind == DISJOINT);
    App_Init(&a);
    gesture(&a,&k,0,-10);
    assert(a.f.a == 0 && a.relation.kind == LINE_CROSS);
    gesture(&a,&k,100,1);
    gesture(&a,&k,0,10);
    assert(a.f.b == 100 && a.relation.kind == COINCIDENT);
    gesture(&a,&k,100,1);
    gesture(&a,&k,0,1);
    assert(a.f.c == 10 && a.relation.kind == PARALLEL);
    gesture(&a,&k,700,0);
    gesture(&a,&k,100,1);
    gesture(&a,&k,0,1);
    assert(a.f.m == 10 && a.relation.kind == COINCIDENT);
    gesture(&a,&k,700,0);
    assert(a.selected == QUADRATIC && a.slot[QUADRATIC] == 2 && a.f.c == 10);
    puts("board checklist simulated: OK");
}

static void test_graph(void)
{
    struct { unsigned before; Screen s; unsigned after; } guard;
    Relation none = {0};
    int a, x, y; Functions f = {0,0,0,0,999};
    assert(sizeof(guard.s.page) == 1024);
    assert(Math_Eval(125,0,0,-2,24) == 500);
    assert(Math_Eval(-999,0,0,129,24) == -16624359);
    guard.before = guard.after = 0xABCDEF01u;
    for (a = -COEFF_LIMIT; a <= COEFF_LIMIT; ++a) {
        Screen *s = &guard.s;
        Screen_Clear(s);
        f.a = a; Graph_Draw(s, &f, &none);
        assert(guard.before == 0xABCDEF01u && guard.after == 0xABCDEF01u);
        for (x = 0; x < WIDTH; x++) {
            double dx = (x - 64) / 12.0;
            double rise = (a / 100.0) * dx * dx * 12.0;
            int py = 40 - (int)(rise + (rise < 0 ? -0.5 : 0.5));
            if (py >= 16 && py < HEIGHT) assert(pixel(s,x,py));
            assert(!s->page[0][x] && !s->page[1][x]);
            for (y = 16; y < HEIGHT; y++) {
                if (x > 0 && y != 40) assert(pixel(s,x,y) == pixel(s,128-x,y));
                if (x != 64 && ((a >= 0 && y > 40) || (a <= 0 && y < 40)))
                    assert(!pixel(s,x,y));
            }
        }
        if (a == COEFF_LIMIT || a == -COEFF_LIMIT) {
            assert(!pixel(s, 1, 16) && !pixel(s, 1, 63));
        }
    }
    Screen_Dot(&guard.s, INT_MIN, INT_MAX);
    Screen_Dot(&guard.s, WIDTH, 0);
    Screen_Dot(&guard.s, 0, HEIGHT);
    assert(guard.before == guard.after && guard.after == 0xABCDEF01u);
    Functions_Init(&f);
    Graph_Draw(&guard.s, &f, &none);
    assert(pixel(&guard.s,52,28) && pixel(&guard.s,73,31));
    assert(!pixel(&guard.s,76,52) && !pixel(&guard.s,71,33));
    f.k = 999; f.m = -999;
    Graph_Draw(&guard.s, &f, &none);
    assert(pixel(&guard.s,76,42) && !pixel(&guard.s,76,46));
    puts("graph: all 1999 coefficients OK");
}

static void check_marker(const Screen *s, int x, int y)
{
    int i, j;
    for (i = -2; i <= 2; ++i) for (j = -2; j <= 2; ++j) {
        int d = i*i + j*j;
        if (x+i < 0 || x+i >= WIDTH || y+j < 16 || y+j >= HEIGHT) continue;
        if (d <= 5) assert(pixel(s,x+i,y+j) == (!d || d >= 4));
    }
}

static void test_markers(void)
{
    Screen s, plain;
    App a;
    Relation none = {0};
    int x;
    Screen_Clear(&s);
    Screen_Clear(&plain);
    App_Init(&a);
    App_Draw(&a, &s, 4, 0, 0, 0);
    check_marker(&s,64,40);
    check_marker(&s,76,28);
    a.f.c = 25;
    Relation_Analyze(&a.f, &a.relation);
    Graph_Draw(&s,&a.f,&a.relation);
    check_marker(&s,70,34);
    a.f.c = 26;
    Relation_Analyze(&a.f, &a.relation);
    Graph_Draw(&s,&a.f,&a.relation);
    Graph_Draw(&plain,&a.f,&none);
    assert(!memcmp(s.page[2],plain.page[2],6*WIDTH));
    a.f.a = 0; a.f.c = 200;
    Relation_Analyze(&a.f, &a.relation);
    Graph_Draw(&s,&a.f,&a.relation);
    check_marker(&s,88,16);
    for (x = 0; x < WIDTH; ++x) {
        plain.page[0][x] = s.page[0][x];
        plain.page[1][x] = s.page[1][x];
    }
    a.f.c = 201;
    Relation_Analyze(&a.f, &a.relation);
    Graph_Draw(&s,&a.f,&a.relation);
    Graph_Draw(&plain,&a.f,&none);
    assert(!memcmp(s.page,plain.page,sizeof s.page));
    a.f.a = 999; a.f.b = 999; a.f.c = 998; a.f.k = -998;
    Relation_Analyze(&a.f, &a.relation);
    assert(a.relation.count == 2 && a.relation.delta == 1);
    Graph_Draw(&s,&a.f,&a.relation);
    Graph_Draw(&plain,&a.f,&none);
    assert(!memcmp(s.page,plain.page,sizeof s.page)); /* both above viewport */
    a.f.b = 1; a.f.c = a.f.k = 0;
    Relation_Analyze(&a.f, &a.relation);
    assert(a.relation.count == 2);
    Graph_Draw(&s,&a.f,&a.relation);
    check_marker(&s,64,40); /* two distinct roots round to the same pixel */
    puts("visible, clipped, offscreen, overlapping and stale markers: OK");
}

static void test_screen(void)
{
    Screen s, old;
    App a;
    int i;
    static const Functions examples[] = {
        {100,0,0,100,0}, {100,0,25,100,0}, {100,0,50,100,0},
        {0,-50,0,100,0}, {0,50,0,50,-100}, {0,50,-100,50,-100}
    };
    FILE *f = fopen("preview.bin", "wb");
    assert(f);
    App_Init(&a);
    Screen_Check(&old, 0);
    Screen_Check(&s, 1);
    assert(pixel(&s,0,0) && pixel(&s,127,63) && memcmp(&old,&s,sizeof s));
    for (i = 0; i < 6; i++) {
        a.f = examples[i];
        Relation_Analyze(&a.f, &a.relation);
        a.selected = i >= 3 ? LINE : QUADRATIC;
        a.slot[QUADRATIC] = i ? 2 : 0;
        a.slot[LINE] = i == 4 ? 1 : 0;
        a.stepIndex = i%3;
        App_Draw(&a, &s, 4, 0, 0, 0);
        {
            int x;
            for (x = 0; x < WIDTH; ++x) assert(!(s.page[0][x] & 128));
        }
        if (i) assert(memcmp(&old.page[0][65],&s.page[0][65],63) && memcmp(old.page[1],s.page[1],128));
        assert(fwrite(&s,1,sizeof s.page,f) == sizeof s.page);
        old = s;
    }
    assert(!fclose(f));
    App_Draw(&a, &s, 2, -40, 1, 0);
    assert(s.page[4][0] && s.page[5][0]);
    App_Draw(&a, &s, 3, 0, 0, 0);
    for (i = 2; i < 8; i++) assert(!s.page[i][0]);
    puts("screen: OK");
}

void test_relation(void);

int main(void)
{
    test_relation();
    test_encoder();
    test_input();
    test_controls();
    test_lesson();
    test_graph();
    test_markers();
    test_screen();
    return 0;
}
