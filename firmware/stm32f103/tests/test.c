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
    Key k = {0,0};
    Encoder e;
    int j;
    App_Init(&a);
    assert(a.a100 == 50 && App_Step(&a) == 10);
    Encoder_Init(&e, 0);
    for (j = 0; j < EDGES_PER_CLICK; j++) {
        static const uint8_t forward[] = {1,3,2,0};
        App_Input(&a, Encoder_Update(&e, forward[j]) * ENCODER_SIGN);
    }
    assert(a.a100 == 60);
    App_Input(&a, LEFT);
    assert(a.a100 == 50);
    for (j = 0; j < 40; j++) assert(!Key_Sample(&k, j%2 == 0));
    for (j = 0; j < 19; j++) assert(!Key_Sample(&k, 1));
    assert(Key_Sample(&k, 1));
    App_Input(&a, PRESS);
    assert(App_Step(&a) == 1);
    for (j = 0; j < 5000; j++) assert(!Key_Sample(&k, 1));
    App_Input(&a, RIGHT);
    assert(a.a100 == 51);
    for (j = 0; j < 19; j++) assert(!Key_Sample(&k, 0));
    assert(!Key_Sample(&k, 1));
    for (j = 0; j < 20; j++) assert(!Key_Sample(&k, 0));
    for (j = 0; j < 20; j++) if (Key_Sample(&k, 1)) App_Input(&a, PRESS);
    assert(App_Step(&a) == 100);
    App_Input(&a, LEFT);
    assert(a.a100 == -49);
    App_Input(&a, PRESS);
    assert(App_Step(&a) == 10);
    for (j = 0; j < 1100000; j++) App_Input(&a, RIGHT);
    assert(a.a100 == A_LIMIT && a.count == 999999);
    for (j = 0; j < 2100000; j++) App_Input(&a, LEFT);
    assert(a.a100 == -A_LIMIT && a.count == -999999);
    puts("interaction, debounce, limits: OK");
}

static void test_graph(void)
{
    struct { unsigned before; Screen s; unsigned after; } guard;
    int a, x, y;
    assert(sizeof(Screen) == 1024);
    assert(Math_Quadratic(125, -2) == 500);
    assert(Math_Quadratic(-999, 129) == -16624359);
    guard.before = guard.after = 0xABCDEF01u;
    for (a = -A_LIMIT; a <= A_LIMIT; ++a) {
        Screen *s = &guard.s;
        Screen_Clear(s);
        Graph_Draw(s, a);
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
        if (a == A_LIMIT || a == -A_LIMIT) {
            assert(!pixel(s, 1, 16) && !pixel(s, 1, 63));
        }
    }
    Screen_Dot(&guard.s, INT_MIN, INT_MAX);
    Screen_Dot(&guard.s, WIDTH, 0);
    Screen_Dot(&guard.s, 0, HEIGHT);
    assert(guard.before == guard.after && guard.after == 0xABCDEF01u);
    puts("graph: all 1999 coefficients OK");
}

static void test_screen(void)
{
    Screen s, old;
    App a;
    int i;
    const int coeff[] = {50,0,-49};
    FILE *f = fopen("preview.bin", "wb");
    assert(f);
    App_Init(&a);
    Screen_Check(&old, 0);
    Screen_Check(&s, 1);
    assert(pixel(&s,0,0) && pixel(&s,127,63) && memcmp(&old,&s,sizeof s));
    for (i = 0; i < 3; i++) {
        a.a100 = coeff[i];
        a.stepIndex = i;
        App_Draw(&a, &s, 4, 0, 0, 0);
        if (i) assert(memcmp(old.page[0],s.page[0],128) && memcmp(old.page[1],s.page[1],128));
        assert(fwrite(&s,1,sizeof s,f) == sizeof s);
        old = s;
    }
    assert(!fclose(f));
    App_Draw(&a, &s, 2, -40, 1, 0);
    assert(s.page[4][0] && s.page[5][0]);
    App_Draw(&a, &s, 3, 0, 0, 0);
    for (i = 2; i < 8; i++) assert(!s.page[i][0]);
    puts("screen: OK");
}

int main(void)
{
    test_encoder();
    test_input();
    test_graph();
    test_screen();
    return 0;
}
