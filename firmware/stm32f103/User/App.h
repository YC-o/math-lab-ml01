#ifndef ML01_APP_H
#define ML01_APP_H
#include "Screen.h"
#include "FunctionManager.h"
#include "RelationAnalyzer.h"
enum { LEFT = -1, NONE = 0, RIGHT = 1, PRESS, SWITCH_FUNCTION,
       PREV_PARAM, NEXT_PARAM, KEY_DOWN, ADVANCE_PARAM, TOGGLE_PAGE, HOME };
typedef enum { MAIN_PAGE, ABOUT_PAGE, COUNT_PAGE, TYPE_PAGE, GRAPH_PAGE, PARAM_PAGE } Page;
typedef struct {
    Page page, resume;
    int cursor, quantity, configuring;
    FunctionType draft[MAX_FUNCTIONS];
    Functions f;
    Relation relation;
    int selected, stepIndex, count;
} App;
void App_Init(App *app);
int App_Step(const App *app);
void App_Input(App *app, int event);
void App_Draw(const App *app, Screen *s, int stage, int edges, int invalid, int dropped);
#endif
