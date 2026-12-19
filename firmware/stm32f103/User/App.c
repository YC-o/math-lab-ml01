#include "App.h"
#include "Graph.h"
#include <string.h>

void App_Init(App *app)
{
    Functions_Init(&app->f);
    Relation_Analyze(&app->f, &app->relation);
    app->page = GRAPH_PAGE;
    app->selected = F1;
    app->slot = 0;
    app->stepIndex = app->count = 0;
}

int App_Step(const App *app)
{
    static const int steps[] = {100, 10, 1};
    return steps[app->stepIndex];
}

void App_Input(App *app, int event)
{
    int id = app->selected;
    int n = PARAM_COUNT;
    if (event == PRESS) {
        app->stepIndex = (app->stepIndex + 1) % 3;
    } else if (event == SWITCH_FUNCTION) {
        app->selected = (id + 1) % FUNCTION_COUNT;
    } else if (event == TOGGLE_PAGE) {
        app->page = app->page == GRAPH_PAGE ? PARAM_PAGE : GRAPH_PAGE;
    } else if (event == ADVANCE_PARAM) {
        if (++app->slot == n) {
            app->slot = 0;
            app->selected = (id + 1) % FUNCTION_COUNT;
        }
    } else if (event == PREV_PARAM || event == NEXT_PARAM) {
        app->slot = (app->slot + (event == NEXT_PARAM ? 1 : n-1)) % n;
    } else if (event == LEFT || event == RIGHT) {
        Functions_Adjust(&app->f, id, app->slot, event * App_Step(app));
        Relation_Analyze(&app->f, &app->relation);
        if ((event == RIGHT && app->count < 999999) ||
            (event == LEFT && app->count > -999999)) app->count += event;
    }
}

static const char *const labels[] = {"1", "0.1", "0.01"};
static const char *const names[] = {"a", "h", "k"};

static void parameter_row(const App *app, Screen *s, int p)
{
    int id, x;
    if (p == 0) {
        Screen_Text(s, 0, p, app->selected == F1 ? "EDIT F1" : "EDIT F2");
        Screen_Text(s, 48, p, names[app->slot]);
        Screen_Text(s, 70, p, "STEP:");
        Screen_Text(s, 100, p, labels[app->stepIndex]);
    } else if (p == 2) {
        Screen_Text(s, 20, p, "F1");
        Screen_Text(s, 88, p, "F2");
        for (x = 0; x < 16; ++x) {
            Screen_Dot(s, 36+x, 19);
            if (x%6 < 4) Screen_Dot(s, 104+x, 19);
        }
    } else if (p%2 && p >= 3) {
        int slot = (p-3)/2;
        for (id = F1; id <= F2; ++id) {
            const Parabola *v = &app->f.curve[id];
            int left = id*68;
            int value = slot == 0 ? v->a : slot == 1 ? v->h : v->k;
            Screen_Text(s, left+8, p, names[slot]);
            Screen_Text(s, left+14, p, "=");
            Screen_Number(s, left+20, p, value, 2);
            if (app->selected == id && app->slot == slot)
                for (x = left+4; x < left+54; ++x) s->page[p][x] ^= 0xff;
        }
    }
}

static void field(Screen *s, int i, int active, const char *name, int value)
{
    int x = i * 42;
    if (i == active) Screen_Text(s, x, 1, ">");
    Screen_Text(s, x+6, 1, name);
    Screen_Number(s, x+12, 1, value, 2);
}

static void text_page(const App *app, Screen *s, int p, int params, const char *label, int value)
{
    int id = app->selected, active = app->slot, x;
    uint8_t old[WIDTH];
    memcpy(old, s->page[p], WIDTH);
    memset(s->page[p], 0, WIDTH);
    if (params) {
        parameter_row(app, s, p);
    } else if (p >= 2) {
        if (label) {
            Screen_Text(s, 0, p, label);
            Screen_Number(s, 48, p, value, 0);
        }
    } else if (p == 0) {
        Screen_Text(s, 0, 0, id == F1 ? "F1" : "F2");
        for (x = 14; x < 24; ++x)
            if (id == F1 || (x-14)%6 < 3) Screen_Dot(s, x, 3);
        Screen_Text(s, 27, 0, "S:");
        Screen_Text(s, 39, 0, labels[app->stepIndex]);
        Screen_Relation(s, app->relation.kind);
    } else {
        const Parabola *v = &app->f.curve[id];
        field(s, 0, active, "a", v->a);
        field(s, 1, active, "h", v->h);
        field(s, 2, active, "k", v->k);
    }
    for (x = 0; x < WIDTH; ++x) Screen_Changed(s, p, x, old[x]);
}

void App_Draw(const App *app, Screen *s, int stage, int edges, int invalid, int dropped)
{
    int p;
    if (stage == 4 && app->page == PARAM_PAGE) {
        for (p = 0; p < HEIGHT/8; ++p) text_page(app, s, p, 1, NULL, 0);
        return;
    }
    text_page(app, s, 0, 0, NULL, 0);
    text_page(app, s, 1, 0, NULL, 0);
    if (stage == 4) {
        Graph_Draw(s, &app->f, &app->relation);
    } else {
        static const char *const diag[] = {NULL,"COUNT","EDGES","BAD","DROP",NULL};
        int values[] = {0, app->count, edges, invalid, dropped, 0};
        for (p = 2; p < HEIGHT/8; ++p)
            text_page(app, s, p, 0, stage == 2 ? diag[p-2] : NULL, values[p-2]);
    }
}
