#include "App.h"
#include "Graph.h"
#include <string.h>

void App_Init(App *app)
{
    Functions_Init(&app->f);
    Relation_Analyze(&app->f, &app->relation);
    app->selected = QUADRATIC;
    app->slot[QUADRATIC] = app->slot[LINE] = 0;
    app->stepIndex = app->count = 0;
}

int App_Step(const App *app)
{
    static const int steps[] = {10, 1, 100};
    return steps[app->stepIndex];
}

void App_Input(App *app, int event)
{
    int id = app->selected;
    int n = Functions_Slots(id);
    if (event == PRESS) {
        app->stepIndex = (app->stepIndex + 1) % 3;
    } else if (event == SWITCH_FUNCTION) {
        app->selected = (id + 1) % FUNCTION_COUNT;
    } else if (event == PREV_PARAM || event == NEXT_PARAM) {
        app->slot[id] = (app->slot[id] + (event == NEXT_PARAM ? 1 : n-1)) % n;
    } else if (event == LEFT || event == RIGHT) {
        Functions_Adjust(&app->f, id, app->slot[id], event * App_Step(app));
        Relation_Analyze(&app->f, &app->relation);
        if ((event == RIGHT && app->count < 999999) ||
            (event == LEFT && app->count > -999999)) app->count += event;
    }
}

static void field(Screen *s, int i, int active, const char *name, int value)
{
    int x = i * 42;
    if (i == active) Screen_Text(s, x, 1, ">");
    Screen_Text(s, x+6, 1, name);
    Screen_Number(s, x+12, 1, value, 2);
}

static void text_page(const App *app, Screen *s, int p, const char *label, int value)
{
    static const char *const labels[] = {"0.1", "0.01", "1"};
    int id = app->selected, active = app->slot[id], x;
    uint8_t old[WIDTH];
    memcpy(old, s->page[p], WIDTH);
    memset(s->page[p], 0, WIDTH);
    if (p >= 2) {
        if (label) {
            Screen_Text(s, 0, p, label);
            Screen_Number(s, 48, p, value, 0);
        }
    } else if (p == 0) {
        Screen_Text(s, 0, 0, id == QUADRATIC ? "F1" : "F2");
        for (x = 14; x < 24; ++x)
            if (id == QUADRATIC || (x-14)%6 < 3) Screen_Dot(s, x, 3);
        Screen_Text(s, 27, 0, "S:");
        Screen_Text(s, 39, 0, labels[app->stepIndex]);
        Screen_Relation(s, app->relation.kind);
    } else if (id == QUADRATIC) {
        field(s, 0, active, "a", app->f.a);
        field(s, 1, active, "b", app->f.b);
        field(s, 2, active, "c", app->f.c);
    } else {
        field(s, 0, active, "k", app->f.k);
        field(s, 1, active, "m", app->f.m);
    }
    for (x = 0; x < WIDTH; ++x) Screen_Changed(s, p, x, old[x]);
}

void App_Draw(const App *app, Screen *s, int stage, int edges, int invalid, int dropped)
{
    text_page(app, s, 0, NULL, 0);
    text_page(app, s, 1, NULL, 0);
    if (stage == 4) {
        Graph_Draw(s, &app->f, &app->relation);
    } else {
        static const char *const names[] = {NULL,"COUNT","EDGES","BAD","DROP",NULL};
        int values[] = {0, app->count, edges, invalid, dropped, 0};
        int p;
        for (p = 2; p < HEIGHT/8; ++p)
            text_page(app, s, p, stage == 2 ? names[p-2] : NULL, values[p-2]);
    }
}
