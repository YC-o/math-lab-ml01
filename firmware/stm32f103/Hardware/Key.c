#include "Key.h"
#include "App.h"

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

/* Defer the action until release so a chord never changes the step. */
int Key_Poll(Key *key, int down)
{
    int wasDown = key->pressed;
    if (Key_Sample(key, down)) {
        key->turned = 0;
        key->held = 0;
        return KEY_DOWN;
    }
    if (wasDown && key->held < 2000) ++key->held;
    if (wasDown && !key->pressed && !key->turned)
        return key->held >= 600 ? SWITCH_FUNCTION : PRESS;
    return NONE;
}

/* Same timing as PB11, but this key never modifies a turn. */
int Key_PagePoll(Key *key, int down)
{
    int event = Key_Poll(key, down);
    if (event == PRESS) return ADVANCE_PARAM;
    if (event == SWITCH_FUNCTION) return key->held >= 2000 ? HOME : TOGGLE_PAGE;
    return NONE;
}

int Key_Turn(Key *key, int direction)
{
    if (!key->pressed) return direction;
    key->turned = 1;
    return direction == RIGHT ? NEXT_PARAM : PREV_PARAM;
}
