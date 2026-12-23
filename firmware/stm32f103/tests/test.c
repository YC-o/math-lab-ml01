#include "App.h"
#include "Config.h"
#include "Encoder.h"
#include "Graph.h"
#include "Key.h"
#include "MathEngine.h"
#include <assert.h>
#include <limits.h>
#include <math.h>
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

static void start(App *a, int n, int code)
{
    int i;
    App_Init(a);
    App_Input(a,PRESS);
    while (a->cursor != n-1) App_Input(a,RIGHT);
    App_Input(a,PRESS);
    for (i = 0; i < n; ++i) {
        int t = code%3;
        assert(a->configuring == i && a->page == TYPE_PAGE);
        while (t--) App_Input(a,RIGHT);
        App_Input(a,PRESS);
        code /= 3;
    }
    assert(a->page == GRAPH_PAGE && a->f.count == n && !a->selected);
}

static void test_input(void)
{
    App a;
    int n, code, id, slot, cases = 0;
    Screen s = {0};
    App_Init(&a);
    assert(a.page == MAIN_PAGE);
    App_Input(&a,LEFT);
    App_Input(&a,PRESS);
    assert(a.page == ABOUT_PAGE);
    App_Input(&a,SWITCH_FUNCTION);
    App_Input(&a,RIGHT);
    App_Input(&a,PRESS);
    assert(a.page == COUNT_PAGE);
    App_Input(&a,LEFT);
    App_Input(&a,PRESS);
    App_Input(&a,RIGHT);
    App_Input(&a,PRESS);
    App_Input(&a,ADVANCE_PARAM);
    assert(a.cursor == QUADRATIC && !a.configuring);
    App_Input(&a,SWITCH_FUNCTION);
    assert(a.page == COUNT_PAGE && a.cursor == 2);
    App_Input(&a,ADVANCE_PARAM);
    assert(a.page == MAIN_PAGE);
    for (n = 1; n <= 3; ++n) for (code = 0; code < (n == 1 ? 3 : n == 2 ? 9 : 27); ++code) {
        int types = code;
        ++cases;
        start(&a,n,code);
        App_Draw(&a,&s,4,0,0,0);
        for (id = 0; id < n; ++id) {
            Function *p = &a.f.curve[id];
            int m = specs[p->type].count;
            assert((int)p->type == types%3 && a.selected == id && p->visible);
            types /= 3;
            for (slot = 0; slot < m; ++slot) {
                assert(slot == p->slot && p->value[slot] == (slot ? 0 : 100));
                App_Input(&a,LEFT);
                assert(p->value[slot] == (slot ? -100 : 0));
                Function_Adjust(p,INT_MAX);
                assert(p->value[slot] == 999 && !Function_Adjust(p,1));
                Function_Adjust(p,INT_MIN);
                assert(p->value[slot] == -999 && !Function_Adjust(p,-1));
                App_Input(&a,ADVANCE_PARAM);
            }
            assert(!p->slot && a.selected == id);
            App_Input(&a,PREV_PARAM);
            App_Input(&a,SWITCH_FUNCTION);
            App_Draw(&a,&s,4,0,0,0);
        }
        for (id = 0; id < n; ++id) {
            Function *p = &a.f.curve[id];
            assert(a.selected == id && p->slot == specs[p->type].count-1);
            assert(p->value[p->slot] == -999);
            App_Input(&a,SWITCH_FUNCTION);
        }
        App_Input(&a,TOGGLE_PAGE);
        App_Input(&a,HOME);
        App_Input(&a,RIGHT);
        App_Input(&a,PRESS);
        App_Input(&a,PRESS);
        App_Input(&a,SWITCH_FUNCTION);
        App_Input(&a,SWITCH_FUNCTION);
        App_Input(&a,LEFT);
        App_Input(&a,PRESS);
        assert(a.page == PARAM_PAGE && a.f.count == n && a.f.curve[0].value[0] == -999);
        App_Input(&a,HOME);
        App_Input(&a,RIGHT);
        App_Input(&a,PRESS);
        App_Input(&a,PRESS);
        App_Input(&a,PRESS);
        assert(a.page == GRAPH_PAGE && a.f.count == 1 && a.f.curve[0].value[0] == 100);
    }
    assert(cases == 39);
    puts("39 menu combinations, cancel, resume, per-function slots and limits OK");
}

static void test_sample(void)
{
    Function p = {LINEAR,{100,-225,0},0,1,SOLID};
    int t, n, i;
    for (t = 0; t < 3; ++t) {
        p.type = (FunctionType)t;
        for (i = -999; i <= 999; ++i) {
            p.value[0] = i;
            p.value[1] = i;
            p.value[2] = -i;
            for (n = -129; n <= 129; ++n) {
                int h, ok = t != INVERSE || n;
                double x = n/24.0, y = 0, ref;
                assert(Math_Defined(&p,x) == ok && Math_Eval(&p,x,&y) == ok);
                assert(Math_Sample(&p,n,&h) == ok);
                if (!ok) continue;
                ref = i/100.0;
                if (t == LINEAR) ref *= x+1;
                else if (t == INVERSE) ref /= x;
                else ref *= (x-ref)*(x-ref)-1;
                assert(fabs(y-ref) < 1e-9 && fabs(h-12*ref) <= 0.500000001);
            }
        }
    }
    puts("three domains, values and 1553223 half-pixel samples OK");
}

static void test_graph(void)
{
    struct { unsigned before; Screen s; unsigned after; } guard;
    Relation none = {0};
    int a, x, y; Functions f;
    FunctionType types[] = {QUADRATIC,QUADRATIC,INVERSE};
    Functions_Create(&f,1,types);
    assert(sizeof(guard.s.page) == 1024);
    guard.before = guard.after = 0xABCDEF01u;
    for (a = -COEFF_LIMIT; a <= COEFF_LIMIT; ++a) {
        Screen *s = &guard.s;
        Screen_Clear(s);
        f.curve[0].value[0] = a; Graph_Draw(s, &f, &none);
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
    Functions_Create(&f,2,types);
    Graph_Draw(&guard.s, &f, &none);
    assert(pixel(&guard.s,52,28) && pixel(&guard.s,76,28));
    f.curve[0].value[2] = 999;
    Graph_Draw(&guard.s, &f, &none);
    assert(pixel(&guard.s,52,28) || pixel(&guard.s,76,28) || pixel(&guard.s,75,30));
    Functions_Create(&f,3,types);
    f.curve[0].visible = f.curve[1].visible = 0;
    f.curve[2].style = SOLID;
    for (a = -999; a <= 999; ++a) {
        f.curve[2].value[0] = a;
        Graph_Draw(&guard.s,&f,&none);
        for (y = 16; y < 64; ++y)
            assert(pixel(&guard.s,64,y) == ((y-16)%6 == 0 && y != 40));
        if (a == 100) assert(pixel(&guard.s,76,28) && pixel(&guard.s,52,52));
        if (!a) assert(pixel(&guard.s,63,40) && pixel(&guard.s,65,40));
        if (a == 1) assert(pixel(&guard.s,63,63) && pixel(&guard.s,65,16));
        if (a == -1) assert(pixel(&guard.s,63,16) && pixel(&guard.s,65,63));
    }
    puts("graph: 1999 parabola and inverse coefficients, clipping and gaps OK");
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
    Functions f;
    FunctionType types[] = {QUADRATIC,QUADRATIC};
    Relation r, none = {0};
    Functions_Create(&f,2,types);
    f.curve[1].value[0] = -100;
    f.curve[1].value[2] = 200;
    Relation_Analyze(f.curve,f.curve+1,&r);
    Graph_Draw(&s,&f,&r);
    check_marker(&s,52,28);
    check_marker(&s,76,28);
    f.curve[1].value[2] = 0;
    Relation_Analyze(f.curve,f.curve+1,&r);
    Graph_Draw(&s,&f,&r);
    check_marker(&s,64,40);
    f.curve[1].value[2] = 400;
    Relation_Analyze(f.curve,f.curve+1,&r);
    Graph_Draw(&s,&f,&r);
    check_marker(&s,81,16);
    f.curve[1].value[2] = 401;
    Relation_Analyze(f.curve,f.curve+1,&r);
    assert(r.count == 2);
    Graph_Draw(&s,&f,&r);
    Graph_Draw(&plain,&f,&none);
    assert(!memcmp(s.page,plain.page,sizeof s.page));
    f.curve[0].value[0] = 999;
    f.curve[1].value[0] = -999;
    f.curve[1].value[2] = 1;
    Relation_Analyze(f.curve,f.curve+1,&r);
    assert(r.count == 2);
    Graph_Draw(&s,&f,&r);
    check_marker(&s,64,40);
    f.curve[0].value[0] = 2;
    f.curve[1].value[0] = 1;
    f.curve[0].value[1] = f.curve[1].value[1] = -999;
    f.curve[1].value[2] = 22;
    Relation_Analyze(f.curve,f.curve+1,&r);
    assert(r.count == 2 && r.point[0].x < -6);
    Graph_Draw(&s,&f,&r);
    check_marker(&s,0,35);
    f.curve[1].value[2] = 21;
    Relation_Analyze(f.curve,f.curve+1,&r);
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
    start(&a,3,21); /* line, parabola, inverse */
    assert(a.relation.count == 2);
    for (i = 0; i < 40; ++i) assert(!Key_PagePoll(&next,i%2));
    assert(!Key_PagePoll(&next,0));
    assert(!gesture(&next,1,19,0) && !gesture(&old,0,19,0));
    for (i = 0; i < 60; ++i) {
        App_Input(&a,gesture(&next,1,20,0));
        assert(a.f.curve[0].slot == (i+1)%2 && !a.selected);
    }
    for (i = 0; i < 3; ++i) {
        static const int steps[] = {10,1,100};
        App_Input(&a,gesture(&old,0,599,0));
        assert(App_Step(&a) == steps[i]);
    }
    App_Input(&a,gesture(&old,0,1000,LEFT));
    assert(a.f.curve[0].slot == 1 && !a.stepIndex);
    App_Input(&a,gesture(&next,1,600,0));
    assert(a.page == PARAM_PAGE);
    App_Input(&a,gesture(&old,0,600,0));
    assert(a.selected == 1 && a.relation.count == 1);
    App_Input(&a,Key_Turn(&old,RIGHT));
    assert(a.f.curve[1].value[0] == 200 && a.relation.kind == ONE_POINT);
    App_Input(&a,gesture(&next,1,599,0));
    App_Input(&a,gesture(&old,0,70,RIGHT));
    assert(a.f.curve[1].slot == 2 && !a.stepIndex);
    App_Input(&a,gesture(&next,1,1999,0));
    assert(a.page == GRAPH_PAGE);
    for (i = 0; i < 620; ++i) {
        App_Input(&a,Key_Poll(&old,i < 600));
        App_Input(&a,Key_PagePoll(&next,i < 600));
    }
    assert(a.page == PARAM_PAGE && a.selected == 2 && a.relation.count == 2);
    App_Input(&a,gesture(&next,1,2000,0));
    assert(a.page == MAIN_PAGE);
    App_Input(&a,gesture(&old,0,50,0));
    assert(a.page == PARAM_PAGE && a.selected == 2);
    App_Input(&a,gesture(&next,1,3000,0));
    assert(a.page == MAIN_PAGE);
    puts("debounce, rapid, alternate, overlapping, long and chord gestures OK");
}

static void test_about(void)
{
    App a;
    Screen s = {0}, expected = {0}, menu = {0};
    FILE *f;
    int i;
    const int back[] = {PRESS, ADVANCE_PARAM};
    App_Init(&a);
    App_Input(&a,RIGHT);
    App_Draw(&a,&menu,4,0,0,0);
    Screen_Text(&expected,18,0,"ML-01 V1.0");
    for (i = 0; i < 2; ++i) {
        App_Input(&a,PRESS);
        assert(a.page == ABOUT_PAGE);
        App_Draw(&a,&s,4,0,0,0);
        assert(!memcmp(s.page[0],expected.page[0],WIDTH));
        if (!i) {
            f = fopen("about.bin","wb");
            assert(f && fwrite(s.page,1,sizeof s.page,f) == sizeof s.page);
            assert(!fclose(f));
        }
        App_Input(&a,back[i]);
        assert(a.page == MAIN_PAGE && a.cursor == 1);
        App_Draw(&a,&s,4,0,0,0);
        assert(!memcmp(s.page,menu.page,sizeof s.page));
    }
    puts("ABOUT V1.0, PB11/PB15 menu return and focus OK");
}

static void test_screen(void)
{
    App a;
    Screen s = {0}, fresh = {0};
    int i;
    FILE *f = fopen("preview.bin","wb");
    assert(f);
    App_Init(&a);
    for (i = 0; i < 12; ++i) {
        if (i == 1) {
            App_Input(&a,PRESS);
            App_Input(&a,LEFT);
        }
        if (i == 2) {
            App_Input(&a,PRESS);
            App_Input(&a,PRESS);
            App_Input(&a,RIGHT);
        }
        if (i == 3) start(&a,3,21);
        if (i == 4 || i == 5) App_Input(&a,SWITCH_FUNCTION);
        if (i == 6) App_Input(&a,TOGGLE_PAGE);
        if (i == 7) {
            int j, k;
            start(&a,3,13);
            for (j = 0; j < 3; ++j)
                for (k = 0; k < 3; ++k) a.f.curve[j].value[k] = -999;
            a.selected = 2;
            a.f.curve[2].slot = a.stepIndex = 2;
            App_Input(&a,TOGGLE_PAGE);
        }
        if (i == 8) start(&a,2,4);
        if (i == 9) start(&a,1,2);
        if (i == 10) {
            start(&a,2,7);
            App_Input(&a,PREV_PARAM);
            App_Input(&a,LEFT);
            App_Input(&a,LEFT);
            App_Input(&a,LEFT);
            assert(a.relation.kind == THREE_POINTS);
        }
        if (i == 11) {
            start(&a,2,6);
            App_Input(&a,LEFT);
            App_Input(&a,SWITCH_FUNCTION);
            App_Input(&a,LEFT);
            assert(a.relation.kind == PUNCTURED);
        }
        App_Draw(&a,&s,4,0,0,0);
        Screen_Clear(&fresh);
        App_Draw(&a,&fresh,4,0,0,0);
        assert(!memcmp(s.page,fresh.page,sizeof s.page));
        if (i == 7) assert(s.page[6][125] == 255 && !s.page[4][125]);
        assert(fwrite(s.page,1,sizeof s.page,f) == sizeof s.page);
    }
    assert(!fclose(f));
    App_Draw(&a,&s,2,-40,1,0);
    assert(s.page[4][0] && s.page[5][0]);
    App_Draw(&a,&s,3,0,0,0);
    assert(s.page[7][0]);
    puts("page redraw, selection and diagnostics OK");
}

void test_relation(void);
void oracle(void);

int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1],"oracle")) {
        oracle();
        return 0;
    }
    test_relation();
    test_encoder();
    test_input();
    test_sample();
    test_graph();
    test_markers();
    test_controls();
    test_about();
    test_screen();
    return 0;
}
