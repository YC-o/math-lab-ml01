#include "Graph.h"
#include "MathEngine.h"

enum { TOP = 16, X0 = 64, Y0 = 40, SCALE = 12 };

/* Sample column boundaries in half-pixels. x = halfX / (2 * SCALE).
   Pixel height = round(a100 * halfX^2 / (400 * SCALE)). */
static int row(int a100, int halfX)
{
    int n = Math_Quadratic(a100, halfX);
    int divisor = 400 * SCALE;
    return Y0 - (n + (n < 0 ? -divisor/2 : divisor/2)) / divisor;
}

void Graph_Draw(Screen *s, int a100)
{
    int x, y, lo, hi, temp;
    for (x = 0; x < WIDTH; x += 3) Screen_Dot(s, x, Y0);
    for (y = TOP; y < HEIGHT; y += 3) Screen_Dot(s, X0, y);
    for (x = 0; x < WIDTH; ++x) {
        lo = row(a100, 2*(x-X0)-1);
        hi = row(a100, 2*(x-X0)+1);
        if (lo > hi) { temp = lo; lo = hi; hi = temp; }
        /* Clip the interval, not each point. Fully outside => empty. */
        if (lo < TOP) lo = TOP;
        if (hi >= HEIGHT) hi = HEIGHT-1;
        for (y = lo; y <= hi; ++y) Screen_Dot(s, x, y);
    }
}
