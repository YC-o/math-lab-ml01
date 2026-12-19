#include "Graph.h"
#include "MathEngine.h"

enum { TOP = 16, X0 = 64, Y0 = 40, SCALE = 12 };

/* x = n / (2*SCALE). Round signed heights to the nearest pixel. */
static int row(const Parabola *p, int n)
{
    int64_t v = Math_Eval(p, n);
    const int d = 36000000/SCALE;
    return Y0 - (int)((v + (v < 0 ? -d/2 : d/2)) / d);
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
        double x = X0 + r->point[i].x*SCALE;
        double y = Y0 - r->point[i].y*SCALE;
        /* Allow only arithmetic roundoff at exact borders (e.g. sqrt(2)^2).
           Clip before rounding to a pixel, never clamp an outside point. */
        const double eps = 1e-11;
        if (x < -eps || x > WIDTH-1+eps || y < TOP-eps || y > HEIGHT-1+eps)
            continue;
        marks[count].x = (int)(x+0.5);
        marks[count].y = (int)(y+0.5);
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
    int x, y, p, id;
    int left[2] = {row(&f->curve[F1], -2*X0-1), row(&f->curve[F2], -2*X0-1)};
    for (x = 0; x < WIDTH; ++x) {
        uint8_t column[HEIGHT/8] = {0};
        int n = 2*(x-X0);
        if ((x-X0)%4 == 0) dot(column, Y0);
        if (x == X0)
            for (y = TOP; y < HEIGHT; y += 4) dot(column, y);
        for (id = F1; id <= F2; ++id) {
            const Parabola *curve = &f->curve[id];
            int mid = row(curve, n);
            int right = row(curve, n+1);
            int steep = right-left[id] > 1 || left[id]-right > 1;
            if (id == F1 || steep || x%6 < 4) {
                span(column, left[id], mid, id == F2 && steep);
                span(column, mid, right, id == F2 && steep);
            }
            left[id] = right;
        }
        if (count) markers(column, x, marks, count);
        for (p = TOP/8; p < HEIGHT/8; ++p) {
            uint8_t old = s->page[p][x];
            s->page[p][x] = column[p];
            Screen_Changed(s, p, x, old);
        }
    }
}
