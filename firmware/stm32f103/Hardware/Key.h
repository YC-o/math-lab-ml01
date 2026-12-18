#ifndef ML01_KEY_H
#define ML01_KEY_H
#include <stdint.h>
typedef struct { uint8_t pressed, different; } Key;
int Key_Sample(Key *key, int down);
#endif
