#include "App.h"
#include "Graph.h"

void App_Init(App *app)
{
    app->a100 = 50;
    app->stepIndex = app->count = 0;
}

int App_Step(const App *app)
{
    static const int steps[] = {10, 1, 100};
    return steps[app->stepIndex];
}

void App_Input(App *app, int event)
{
    if (event == PRESS) {
        app->stepIndex = (app->stepIndex + 1) % 3;
    } else if (event == LEFT || event == RIGHT) {
        app->a100 += event * App_Step(app);
        if (app->a100 > A_LIMIT) app->a100 = A_LIMIT;
        if (app->a100 < -A_LIMIT) app->a100 = -A_LIMIT;
        if ((event == RIGHT && app->count < 999999) ||
            (event == LEFT && app->count > -999999)) app->count += event;
    }
}

void App_Draw(const App *app, Screen *s, int stage, int edges, int invalid, int dropped)
{
    static const char *const labels[] = {"0.1", "0.01", "1"};
    Screen_Clear(s);
    Screen_Text(s, 0, 0, "ML-01");
    Screen_Text(s, 68, 0, "STEP:");
    Screen_Text(s, 98, 0, labels[app->stepIndex]);
    Screen_Text(s, 0, 1, "y=ax^2");
    Screen_Text(s, 68, 1, "a=");
    Screen_Number(s, 80, 1, app->a100, 2);
    if (stage == 2) {
        Screen_Text(s, 0, 3, "COUNT");
        Screen_Number(s, 48, 3, app->count, 0);
        Screen_Text(s, 0, 4, "EDGES");
        Screen_Number(s, 48, 4, edges, 0);
        Screen_Text(s, 0, 5, "BAD");
        Screen_Number(s, 48, 5, invalid, 0);
        Screen_Text(s, 0, 6, "DROP");
        Screen_Number(s, 48, 6, dropped, 0);
    } else if (stage == 4) {
        Graph_Draw(s, app->a100);
    }
}
