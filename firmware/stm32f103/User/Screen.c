#include "Screen.h"
#include <string.h>

/* Five columns, low bit at top. Only the glyphs used by ML-01. */
/* ASCII placeholders @ and ! represent delta and unequal on the panel. */
static const char symbols[] = "0123456789.-=:^MLSTEPyaxCOUNDBRIFKGbckm><@!hAHVWXQY/";
static const uint8_t font[][5] = {
    {62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},
    {24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},
    {54,73,73,73,54},{6,73,73,41,30},{0,96,96,0,0},{8,8,8,8,8},
    {20,20,20,20,20},{0,54,54,0,0},{4,2,1,2,4},
    {127,2,12,2,127},{127,64,64,64,64},{38,73,73,73,50},{1,1,127,1,1},
    {127,73,73,73,65},{127,9,9,9,6},{12,80,80,80,60},{32,84,84,84,120},
    {68,40,16,40,68},{62,65,65,65,34},{62,65,65,65,62},{63,64,64,64,63},
    {127,2,4,8,127},{127,65,65,34,28},{127,73,73,73,54},{127,9,25,41,70},
    {0,65,127,65,0},{127,9,9,9,1},{127,8,20,34,65},{62,65,73,73,122},
    {127,72,68,68,56},{56,68,68,68,32},{127,16,40,68,0},
    {124,4,24,4,120},{0,65,34,20,8},{8,20,34,65,0},
    {112,76,67,76,112},{84,52,28,22,21},{127,8,4,4,120},
    {126,9,9,9,126},{127,8,8,8,127},{31,32,64,32,31},{63,64,56,64,63},
    {99,20,8,20,99},{62,65,81,33,94},{7,8,112,8,7},{32,16,8,4,2}
};

void Screen_Clear(Screen *s)
{
    memset(s, 0, sizeof(*s));
    memset(s->end, WIDTH, sizeof(s->end));
}

void Screen_Changed(Screen *s, int page, int x, uint8_t old)
{
    if (s->page[page][x] == old) return;
    if (!s->end[page] || x < s->left[page]) s->left[page] = (uint8_t)x;
    if (x >= s->end[page]) s->end[page] = (uint8_t)(x + 1);
}

void Screen_Dot(Screen *s, int x, int y)
{
    if ((unsigned)x < WIDTH && (unsigned)y < HEIGHT)
        s->page[y / 8][x] |= (uint8_t)(1u << (y % 8));
}

void Screen_Text(Screen *s, int x, int page, const char *text)
{
    if ((unsigned)page >= HEIGHT / 8 || x < 0) return;
    while (*text && x <= WIDTH - 5) {
        const char *p = strchr(symbols, *text++);
        if (p) memcpy(&s->page[page][x], font[p - symbols], 5);
        x += 6;
    }
}

/* decimals = 0 for counts, 2 for hundredths. */
void Screen_Number(Screen *s, int x, int page, int value, int decimals)
{
    char buf[16];
    char *p = buf + sizeof(buf);
    unsigned n = value < 0 ? 0u - (unsigned)value : (unsigned)value;
    *--p = 0;
    if (decimals == 2) {
        *--p = (char)('0' + n % 10); n /= 10;
        *--p = (char)('0' + n % 10); n /= 10;
        *--p = '.';
    }
    do {
        *--p = (char)('0' + n % 10);
        n /= 10;
    } while (n);
    if (value < 0) *--p = '-';
    Screen_Text(s, x, page, p);
}

/* ge, gong, gong, dian, chong, he */
static const uint8_t han[][9] = {
    {8,8,4,2,125,2,4,8,8},
    {16,8,68,98,88,64,36,72,16},
    {16,84,52,31,20,31,52,84,16},
    {64,28,20,84,23,22,86,30,64},
    {66,126,107,107,127,107,107,126,66},
    {8,120,84,90,89,90,84,120,8}
};

void Screen_Relation(Screen *s, RelationKind kind)
{
    int i;
    if (kind == PUNCTURED) {
        Screen_Text(s, 70, 0, "SAME x!0");
    } else if (kind == COINCIDENT) {
        memcpy(&s->page[0][108], han[4], 9);
        memcpy(&s->page[0][119], han[5], 9);
    } else {
        Screen_Number(s, 78, 0, (int)kind, 0);
        for (i = 0; i < 4; ++i) memcpy(&s->page[0][86+11*i], han[i], 9);
    }
}

void Screen_Check(Screen *s, int phase)
{
    int i;
    Screen_Clear(s);
    for (i = 0; i < WIDTH; ++i) {
        Screen_Dot(s, i, 0);
        Screen_Dot(s, i, HEIGHT-1);
    }
    for (i = 0; i < HEIGHT; ++i) {
        Screen_Dot(s, 0, i);
        Screen_Dot(s, WIDTH-1, i);
    }
    Screen_Text(s, 49, 2, "ML-01");
    Screen_Text(s, 46, 4, "a=1.00");
    Screen_Text(s, 61, 6, phase ? "1" : "0");
}
