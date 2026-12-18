#include "Key.h"

/* One sample per millisecond. Qualify release too, never auto-repeat. */
int Key_Sample(Key *key, int down)
{
    if (key->pressed == !!down) {
        key->different = 0;
    } else if (++key->different == 20) {
        key->different = 0;
        key->pressed = (uint8_t)!!down;
        return key->pressed;
    }
    return 0;
}
