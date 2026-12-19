#ifndef ML01_APP_H
#define ML01_APP_H
#include "Screen.h"
#include "FunctionManager.h"
#include "RelationAnalyzer.h"
enum { LEFT = -1, NONE = 0, RIGHT = 1, PRESS, SWITCH_FUNCTION,
       PREV_PARAM, NEXT_PARAM, KEY_DOWN, ADVANCE_PARAM, TOGGLE_PAGE };
typedef enum { GRAPH_PAGE, PARAM_PAGE } Page;
typedef struct {
    Page page;
    Functions f;
    Relation relation;
    int selected, slot, stepIndex, count;
} App;
void App_Init(App *app);
int App_Step(const App *app);
void App_Input(App *app, int event);
/* Start with a zeroed or cleared Screen. */
void App_Draw(const App *app, Screen *s, int stage, int edges, int invalid, int dropped);
#endif
