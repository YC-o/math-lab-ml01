#ifndef ML01_SCREEN_H
#define ML01_SCREEN_H
#include <stdint.h>
#include "RelationAnalyzer.h"
#define WIDTH 128
#define HEIGHT 64
typedef struct {
    uint8_t page[HEIGHT/8][WIDTH];
    uint8_t left[HEIGHT/8], end[HEIGHT/8]; /* pending [left,end) per page */
} Screen;
void Screen_Changed(Screen *s, int page, int x, uint8_t old);
void Screen_Clear(Screen *s);
void Screen_Dot(Screen *s, int x, int y);
void Screen_Text(Screen *s, int x, int page, const char *text);
void Screen_Number(Screen *s, int x, int page, int value, int decimals);
void Screen_Check(Screen *s, int phase);
void Screen_Relation(Screen *s, RelationKind kind);
#endif
