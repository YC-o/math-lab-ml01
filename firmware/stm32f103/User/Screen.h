#ifndef ML01_SCREEN_H
#define ML01_SCREEN_H
#include <stdint.h>
#define WIDTH 128
#define HEIGHT 64
typedef struct { uint8_t page[HEIGHT/8][WIDTH]; } Screen;
void Screen_Clear(Screen *s);
void Screen_Dot(Screen *s, int x, int y);
void Screen_Text(Screen *s, int x, int page, const char *text);
void Screen_Number(Screen *s, int x, int page, int value, int decimals);
void Screen_Check(Screen *s, int phase);
#endif
