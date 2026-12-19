#include "Screen.h"
#include <string.h>

/* Five columns, low bit at top. Only the glyphs used by ML-01. */
/* ASCII placeholders @ and ! represent delta and unequal on the panel. */
static const char symbols[] = "0123456789.-=:^MLSTEPyaxCOUNDBRIFKGbckm><@!";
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
    {112,76,67,76,112},{84,52,28,22,21}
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

/* Nine columns per glyph: jiao, dian, xiang, qie, ping, xing, chong, he. */
enum { GL_CROSS, GL_POINT, GL_TOUCH, GL_CUT, GL_LEVEL, GL_PARALLEL, GL_SAME, GL_JOIN };
static const uint8_t han[][9] = {
    {66,74,38,42,19,42,38,74,66},
    {64,28,20,84,23,22,86,30,64},
    {58,79,26,34,0,127,85,85,127},
    {4,36,63,20,65,33,31,65,127},
    {9,11,13,9,127,9,13,11,9},
    {20,122,5,0,5,5,69,125,4},
    {66,126,107,107,127,107,107,126,66},
    {8,120,84,90,89,90,84,120,8}
};

void Screen_Relation(Screen *s, RelationKind kind)
{
    const char *reason;
    int first;
    switch (kind) {
    case TWO_POINTS: reason = "@>0 2"; first = GL_CROSS; break;
    case TANGENT:    reason = "@=0";   first = GL_TOUCH; break;
    case DISJOINT:   reason = "@<0 0"; first = GL_CROSS; break;
    case LINE_CROSS: reason = "b!k 1"; first = GL_CROSS; break;
    case PARALLEL:   reason = "b=k c!m"; first = GL_LEVEL; break;
    case COINCIDENT: reason = "b=k c=m"; first = GL_SAME; break;
    default: return;
    }
    Screen_Text(s, 107 - (int)strlen(reason)*6, 0, reason);
    memcpy(&s->page[0][108], han[first], 9);
    memcpy(&s->page[0][119], han[first+1], 9);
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
