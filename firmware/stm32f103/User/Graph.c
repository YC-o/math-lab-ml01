#include "Graph.h"
#include "MathEngine.h"

enum { TOP = 16, X0 = 64, Y0 = 40, SCALE = 12 };

/* x = n / (2*SCALE). Round signed heights to the nearest pixel. */
static int row(int a, int b, int c, int n)
{
    int v = Math_Eval(a, b, c, n, 2*SCALE);
    int d = 400*SCALE;
    return Y0 - (v + (v < 0 ? -d/2 : d/2)) / d;
}

static void dot(uint8_t *column, int y)
{
    column[y/8] |= (uint8_t)(1u << (y%8));
}

/* Clip first. On a steep line, dash along y to avoid losing a whole
   visible segment when its few x columns fall inside the same gap. */
static void span(uint8_t *column, int lo, int hi, int dashed)
{
    int y;
    if (lo > hi) { int tmp = hi; hi = lo; lo = tmp; }
    if (lo < TOP) lo = TOP;
    if (hi >= HEIGHT) hi = HEIGHT - 1;
    for (y = lo; y <= hi; ++y)
        if (!dashed || y%6 < 4) dot(column, y);
}

typedef struct { int x, y; } Marker;

static int visible_points(const Relation *r, Marker *marks)
{
    int i, count = 0;
    for (i = 0; i < r->count; ++i) {
        int64_t x = X0*POINT_UNIT + (int64_t)r->point[i].x*SCALE;
        int64_t y = Y0*POINT_UNIT - (int64_t)r->point[i].y*SCALE;
        if (x < 0 || x > (WIDTH-1)*POINT_UNIT ||
            y < TOP*POINT_UNIT || y > (HEIGHT-1)*POINT_UNIT) continue;
        marks[count].x = ((int)x + POINT_UNIT/2)/POINT_UNIT;
        marks[count].y = ((int)y + POINT_UNIT/2)/POINT_UNIT;
        ++count;
    }
    return count;
}

/* Clear the inside of each ring, then overlay both outlines and centers.
   Nearby roots must not erase one another. */
static void markers(uint8_t *column, int x, const Marker *marks, int count)
{
    int i, y;
    uint8_t ink[HEIGHT/8] = {0};
    for (i = 0; i < count; ++i) {
        int dx = x - marks[i].x;
        if (dx < -2 || dx > 2) continue;
        for (y = marks[i].y-2; y <= marks[i].y+2; ++y) {
            int dy = y - marks[i].y;
            int d = dx*dx + dy*dy;
            if (y < TOP || y >= HEIGHT || d > 5) continue;
            if (!d || d >= 4) dot(ink, y);
            else column[y/8] &= (uint8_t)~(1u << (y%8));
        }
    }
    for (i = TOP/8; i < HEIGHT/8; ++i) column[i] |= ink[i];
}

void Graph_Draw(Screen *s, const Functions *f, const Relation *relation)
{
    Marker marks[2];
    int count = visible_points(relation, marks);
    int x, y, p;
    for (x = 0; x < WIDTH; ++x) {
        uint8_t column[HEIGHT/8] = {0};
        int n = 2*(x-X0);
        int l = row(f->a, f->b, f->c, n-1);
        int r = row(f->a, f->b, f->c, n+1);
        int mid = row(f->a, f->b, f->c, n);
        if ((x-X0)%4 == 0) dot(column, Y0);
        if (x == X0)
            for (y = TOP; y < HEIGHT; y += 4) dot(column, y);
        span(column, l, mid, 0);
        span(column, mid, r, 0);
        if (f->k < -100 || f->k > 100) {
            span(column, row(0,f->k,f->m,n-1), row(0,f->k,f->m,n+1), 1);
        } else if (x%6 < 4) {
            y = row(0, f->k, f->m, n);
            if (y >= TOP && y < HEIGHT) dot(column, y);
        }
        if (count) markers(column, x, marks, count);
        for (p = TOP/8; p < HEIGHT/8; ++p) {
            uint8_t old = s->page[p][x];
            s->page[p][x] = column[p];
            Screen_Changed(s, p, x, old);
        }
    }
}
