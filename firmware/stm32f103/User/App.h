#ifndef ML01_APP_H
#define ML01_APP_H
#include "Screen.h"
#define A_LIMIT 999
enum { LEFT = -1, NONE = 0, RIGHT = 1, PRESS = 2 };
typedef struct { int a100, stepIndex, count; } App;
void App_Init(App *app);
int App_Step(const App *app);
void App_Input(App *app, int event);
void App_Draw(const App *app, Screen *s, int stage, int edges, int invalid, int dropped);
#endif
