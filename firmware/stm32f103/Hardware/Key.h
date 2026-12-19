#ifndef ML01_KEY_H
#define ML01_KEY_H
#include <stdint.h>
typedef struct {
    uint8_t pressed, different, turned;
    uint16_t held;
} Key;
int Key_Sample(Key *key, int down);
int Key_Poll(Key *key, int down);
int Key_PagePoll(Key *key, int down);
int Key_Turn(Key *key, int direction);
#endif
