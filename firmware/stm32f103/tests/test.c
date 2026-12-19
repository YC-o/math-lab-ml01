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
    Encoder_Init(&e,0);
    for (i = 0; i < 10000; ++i) {
        assert(turn(&e,EDGES_PER_CLICK == 4 ? "1320" : "13") == ENCODER_SIGN);
        assert(turn(&e,EDGES_PER_CLICK == 4 ? "2310" : "10") == -ENCODER_SIGN);
    }
    assert(!e.edges && !e.invalid);
    puts("encoder: OK");
}

static void test_input(void)
{
    App a;
    int id, slot;
    App_Init(&a);
    assert(a.relation.kind == COINCIDENT && App_Step(&a) == 100);
    for (id = 0; id < 2; ++id) {
        Parabola *p = &a.f.curve[id];
        int *v[] = {&p->a,&p->h,&p->k};
        assert(p->a == 100 && !p->h && !p->k);
        for (slot = 0; slot < PARAM_COUNT; ++slot) {
            assert(a.selected == id && a.slot == slot);
            App_Input(&a, LEFT);
            assert(*v[slot] == (slot ? -100 : 0));
            Functions_Adjust(&a.f, id, slot, INT_MAX);
            assert(*v[slot] == COEFF_LIMIT);
            Functions_Adjust(&a.f, id, slot, INT_MIN);
            assert(*v[slot] == -COEFF_LIMIT);
            App_Input(&a, NEXT_PARAM);
        }
        App_Input(&a, SWITCH_FUNCTION);
    }
    puts("six parameters and independent limits: OK");
}

static void test_graph(void)
{
    struct { unsigned before; Screen s; unsigned after; } guard;
    Relation none = {0};
    int a, x, y; Functions f = {{{0,0,0},{0,0,999}}};
    assert(sizeof(guard.s.page) == 1024);
    assert(Math_Eval(&f.curve[F2],129) == 360000*999);
    guard.before = guard.after = 0xABCDEF01u;
    for (a = -COEFF_LIMIT; a <= COEFF_LIMIT; ++a) {
        Screen *s = &guard.s;
        Screen_Clear(s);
        f.curve[F1].a = a; Graph_Draw(s, &f, &none);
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
    assert(pixel(&guard.s,52,28) && pixel(&guard.s,76,28));
    f.curve[F1].k = 999;
    Graph_Draw(&guard.s, &f, &none);
    assert(pixel(&guard.s,52,28) || pixel(&guard.s,76,28) || pixel(&guard.s,75,30));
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
    Screen s = {0}, plain = {0};
    Functions f = {{{100,0,0},{-100,0,200}}};
    Relation r, none = {0};
    Relation_Analyze(&f,&r);
    Graph_Draw(&s,&f,&r);
    check_marker(&s,52,28);
    check_marker(&s,76,28);
    f.curve[1].k = 0;
    Relation_Analyze(&f,&r);
    Graph_Draw(&s,&f,&r);
    check_marker(&s,64,40);
    f.curve[1].k = 400;
    Relation_Analyze(&f,&r);
    Graph_Draw(&s,&f,&r);
    check_marker(&s,81,16);
    f.curve[1].k = 401;
    Relation_Analyze(&f,&r);
    assert(r.count == 2);
    Graph_Draw(&s,&f,&r);
    Graph_Draw(&plain,&f,&none);
    assert(!memcmp(s.page,plain.page,sizeof s.page));
    f.curve[0].a = 999;
    f.curve[1].a = -999;
    f.curve[1].k = 1;
    Relation_Analyze(&f,&r);
    assert(r.count == 2);
    Graph_Draw(&s,&f,&r);
    check_marker(&s,64,40);
    f.curve[0].a = 2;
    f.curve[1].a = 1;
    f.curve[0].h = f.curve[1].h = -999;
    f.curve[1].k = 22;
    Relation_Analyze(&f,&r);
    assert(r.count == 2 && r.point[0].x < -6);
    Graph_Draw(&s,&f,&r);
    check_marker(&s,0,35);
    f.curve[1].k = 21;
    Relation_Analyze(&f,&r);
    assert(r.count == 2);
    Graph_Draw(&s,&f,&r);
    Graph_Draw(&plain,&f,&none);
    assert(!memcmp(s.page,plain.page,sizeof s.page));
    puts("markers: visible, clipped, offscreen and coincident pixels OK");
}

static int gesture(Key *k, int page, int ms, int turn)
{
    int i, result = NONE;
    for (i = 0; i < ms+20; ++i) {
        int event = page ? Key_PagePoll(k,i < ms) : Key_Poll(k,i < ms);
        if (turn && i == 35) result = Key_Turn(k,turn);
        if (event && event != KEY_DOWN) {
            assert(!result && i == ms+19);
            result = event;
        }
    }
    return result;
}

static void test_controls(void)
{
    Key old = {0}, next = {0};
    App a;
    int i;
    App_Init(&a);
    for (i = 0; i < 40; ++i) assert(!Key_PagePoll(&next,i%2));
    assert(!Key_PagePoll(&next,0));
    assert(!gesture(&next,1,19,0) && !gesture(&old,0,19,0));
    for (i = 0; i < 60; ++i) {
        App_Input(&a,gesture(&next,1,20,0));
        assert(a.slot == (i+1)%3 && a.selected == (i+1)%6/3);
    }
    for (i = 0; i < 3; ++i) {
        static const int steps[] = {10,1,100};
        App_Input(&a,gesture(&old,0,599,0));
        assert(App_Step(&a) == steps[i]);
    }
    App_Input(&a,gesture(&old,0,1000,LEFT));
    assert(a.slot == 2 && a.selected == F1 && !a.stepIndex);
    App_Input(&a,gesture(&next,1,600,0));
    assert(a.page == PARAM_PAGE && a.slot == 2);
    App_Input(&a,gesture(&old,0,600,0));
    assert(a.selected == F2 && a.slot == 2);
    App_Input(&a,Key_Turn(&old,RIGHT));
    assert(a.f.curve[1].k == 100 && a.relation.kind == DISJOINT);
    App_Input(&a,gesture(&next,1,599,0));
    assert(a.selected == F1 && a.slot == 0);
    App_Input(&a,gesture(&old,0,70,RIGHT));
    assert(a.slot == 1 && !a.stepIndex);
    App_Input(&a,gesture(&next,1,3000,0));
    assert(a.page == GRAPH_PAGE && a.slot == 1);
    for (i = 0; i < 620; ++i) {
        App_Input(&a,Key_Poll(&old,i < 600));
        App_Input(&a,Key_PagePoll(&next,i < 600));
    }
    assert(a.page == PARAM_PAGE && a.selected == F2 && a.slot == 1);
    puts("debounce, rapid, alternate, overlapping, long and chord gestures OK");
}

static void test_screen(void)
{
    static const Functions examples[] = {
        {{{100,0,0},{100,0,0}}}, {{{100,0,0},{100,0,100}}},
        {{{100,0,0},{100,200,0}}}, {{{100,0,0},{-100,0,200}}},
        {{{100,0,0},{-100,0,200}}}, {{{-999,-999,-999},{-999,-999,-999}}}
    };
    App a;
    Screen s = {0}, fresh = {0};
    int i;
    FILE *f = fopen("preview.bin","wb");
    assert(f);
    App_Init(&a);
    for (i = 0; i < 6; ++i) {
        a.f = examples[i];
        a.page = i < 4 ? GRAPH_PAGE : PARAM_PAGE;
        a.selected = i%2;
        a.slot = i%3;
        a.stepIndex = i%3;
        Relation_Analyze(&a.f,&a.relation);
        App_Draw(&a,&s,4,0,0,0);
        Screen_Clear(&fresh);
        App_Draw(&a,&fresh,4,0,0,0);
        assert(!memcmp(s.page,fresh.page,sizeof s.page));
        if (a.page == PARAM_PAGE) {
            assert(s.page[3+2*a.slot][4+68*a.selected] == 255);
            assert(!s.page[3+2*a.slot][4+68*(1-a.selected)]);
        }
        assert(fwrite(s.page,1,sizeof s.page,f) == sizeof s.page);
    }
    assert(!fclose(f));
    App_Draw(&a,&s,2,-40,1,0);
    assert(s.page[4][0] && s.page[5][0]);
    App_Draw(&a,&s,3,0,0,0);
    for (i = 2; i < 8; ++i) assert(!s.page[i][0]);
    puts("page redraw, selection and diagnostics OK");
}

void test_relation(void);

int main(void)
{
    test_relation();
    test_encoder();
    test_input();
    test_graph();
    test_markers();
    test_controls();
    test_screen();
    return 0;
}
