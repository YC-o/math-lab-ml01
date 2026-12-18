#include "Encoder.h"
#include "Config.h"

void Encoder_Init(Encoder *e, uint8_t initial)
{
    e->previous = initial & 3;
    e->partial = e->edges = e->invalid = 0;
}

int Encoder_Update(Encoder *e, uint8_t ab)
{
    /* Rows = old AB, columns = new AB. Positive cycle 00 01 11 10 00. */
    static const int8_t delta[4][4] = {
        {0, 1,-1, 0}, {-1,0,0,1}, {1,0,0,-1}, {0,-1,1,0}
    };
    uint8_t old = e->previous;
    int step;
    ab &= 3;
    e->previous = ab;
    if ((old ^ ab) == 3) {
        /* Missed a state. Never invent a direction. */
        e->partial = 0;
        if (e->invalid < 999999) ++e->invalid;
        return 0;
    }
    step = ENCODER_SIGN * delta[old][ab];
    if ((step > 0 && e->edges < 999999) || (step < 0 && e->edges > -999999))
        e->edges += step;
    e->partial += step;  /* A bounce and its return cancel. */
    if (e->partial == EDGES_PER_CLICK || e->partial == -EDGES_PER_CLICK) {
        e->partial = 0;
        return step;
    }
    return 0;
}
