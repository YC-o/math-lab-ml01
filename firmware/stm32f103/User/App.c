#include "App.h"
#include "Graph.h"
#include <string.h>

static const char *const steps[] = {"1", "0.1", "0.01"};

void App_Init(App *a)
{
    memset(a, 0, sizeof(*a));
    a->page = MAIN_PAGE;
    a->quantity = 1;
}

int App_Step(const App *a)
{
    static const int sizes[] = {100,10,1};
    return sizes[a->stepIndex];
}

/* Three functions: cycle 12, 23, 31 with the edit focus. */
static int partner(const App *a)
{
    return (a->selected+1)%a->f.count;
}

static void analyze(App *a)
{
    if (a->f.count > 1)
        Relation_Analyze(&a->f.curve[a->selected], &a->f.curve[partner(a)], &a->relation);
    else {
        a->relation.kind = DISJOINT;
        a->relation.count = 0;
    }
}

static void begin(App *a)
{
    Functions_Create(&a->f, a->quantity, a->draft);
    a->selected = a->stepIndex = 0;
    a->page = GRAPH_PAGE;
    analyze(a);
}

static void menu_back(App *a)
{
    if (a->page == TYPE_PAGE) {
        if (a->configuring) a->cursor = a->draft[--a->configuring];
        else {
            a->page = COUNT_PAGE;
            a->cursor = a->quantity-1;
        }
    } else if (a->page != MAIN_PAGE) {
        a->cursor = (a->f.count != 0) + (a->page == ABOUT_PAGE);
        a->page = MAIN_PAGE;
    } else if (a->f.count) a->page = a->resume;
}

static void menu(App *a, int event)
{
    int live = a->f.count != 0;
    int n = a->page == MAIN_PAGE ? 2+live :
            a->page == COUNT_PAGE ? MAX_FUNCTIONS : TYPE_COUNT;
    if (event == SWITCH_FUNCTION || event == ADVANCE_PARAM ||
        event == TOGGLE_PAGE || event == HOME) {
        menu_back(a);
    } else if (a->page == ABOUT_PAGE) {
        if (event == PRESS) menu_back(a);
    } else if (event == LEFT || event == RIGHT) {
        a->cursor = (a->cursor+n+event)%n;
    } else if (event == PRESS) {
        if (a->page == MAIN_PAGE) {
            if (a->cursor < live) a->page = a->resume;
            else if (a->cursor == live) {
                memset(a->draft, 0, sizeof(a->draft));
                a->page = COUNT_PAGE;
                a->cursor = 0;
            } else a->page = ABOUT_PAGE;
        } else if (a->page == COUNT_PAGE) {
            a->quantity = a->cursor+1;
            a->configuring = 0;
            a->page = TYPE_PAGE;
            a->cursor = a->draft[0];
        } else {
            a->draft[a->configuring] = (FunctionType)a->cursor;
            if (++a->configuring == a->quantity) begin(a);
            else a->cursor = a->draft[a->configuring];
        }
    }
}

void App_Input(App *a, int event)
{
    Function *p = &a->f.curve[a->selected];
    if ((event == RIGHT && a->count < 999999) ||
        (event == LEFT && a->count > -999999)) a->count += event;
    if (a->page != GRAPH_PAGE && a->page != PARAM_PAGE) {
        menu(a,event);
    } else if (event == HOME) {
        a->resume = a->page;
        a->page = MAIN_PAGE;
        a->cursor = 0;
    } else if (event == PRESS) {
        a->stepIndex = (a->stepIndex+1)%3;
    } else if (event == SWITCH_FUNCTION) {
        a->selected = partner(a);
        analyze(a);
    } else if (event == TOGGLE_PAGE) {
        a->page = a->page == GRAPH_PAGE ? PARAM_PAGE : GRAPH_PAGE;
    } else if (event == ADVANCE_PARAM || event == PREV_PARAM || event == NEXT_PARAM) {
        Function_Select(p, event == PREV_PARAM ? -1 : 1);
    } else if (event == LEFT || event == RIGHT) {
        if (Function_Adjust(p,event*App_Step(a))) analyze(a);
    }
}

static void legend(Screen *s, int x, int row, Style style)
{
    int i;
    for (i = 0; i < 18; ++i)
        if (Function_Ink(style,i)) Screen_Dot(s,x+i,8*row+3);
}

static void menu_row(const App *a, Screen *s, int row)
{
    static const char *const main_items[] = {"RESUME","NEW EXPERIMENT","ABOUT"};
    int i = row-3;
    int live = a->f.count != 0;
    if (a->page == ABOUT_PAGE) {
        if (!row) Screen_Text(s, 18, row, "ML-01 V1.0.6 RC");
        if (row == 2) Screen_Text(s, 0, row, "11 STEP / HOLD FUNC");
        if (row == 3) Screen_Text(s, 0, row, "15 NEXT / HOLD PAGE");
        if (row == 4) Screen_Text(s, 0, row, "15 HOLD 2S FOR MENU");
        if (row == 7) Screen_Text(s, 0, row, "11 OR 15 TO RETURN");
        return;
    }
    if (row == 0) {
        if (a->page == MAIN_PAGE) Screen_Text(s, 9, 0, "ML-01 FUNCTION LAB");
        else if (a->page == COUNT_PAGE) Screen_Text(s, 21, 0, "FUNCTION COUNT");
        else {
            Screen_Text(s, 9, 0, "SELECT F  TYPE");
            Screen_Number(s, 57, 0, a->configuring+1, 0);
            Screen_Number(s, 99, 0, a->configuring+1, 0);
            Screen_Text(s, 105, 0, "/");
            Screen_Number(s, 111, 0, a->quantity, 0);
        }
    } else if (row == 1) {
        int x;
        for (x = 0; x < WIDTH; ++x) Screen_Dot(s,x,11);
    } else if (row == 7) {
        if (a->page == MAIN_PAGE) Screen_Text(s, 0, row, "TURN SELECT   11 OK");
        else Screen_Text(s, 0, row, "11 OK        15 BACK");
    } else if (i >= 0 && i < 3) {
        if (a->page == MAIN_PAGE) {
            if (i >= 2+live) return;
            Screen_Text(s, 20, row, main_items[i+1-live]);
        } else if (a->page == COUNT_PAGE) {
            Screen_Number(s, 20, row, i+1, 0);
            Screen_Text(s, 32, row, i ? "FUNCTIONS" : "FUNCTION");
        } else {
            Screen_Text(s, 20, row, specs[i].name);
        }
        if (i == a->cursor) Screen_Text(s, 6, row, ">");
    }
}

static void field(Screen *s, int x, int row, const Function *p, int slot, int active)
{
    char label[3] = {0,'=',0};
    int i;
    label[0] = specs[p->type].labels[slot];
    Screen_Text(s,x,row,label);
    Screen_Number(s,x+12,row,p->value[slot],2);
    if (active)
        for (i = x; i < x+42; ++i) s->page[row][i] ^= 0xff;
}

static void experiment_row(const App *a, Screen *s, int row, int graph)
{
    int id = a->selected;
    const Function *p = &a->f.curve[id];
    if (!row) {
        Screen_Text(s,0,0,"F /");
        Screen_Number(s,6,0,id+1,0);
        Screen_Number(s,18,0,a->f.count,0);
        legend(s,27,0,p->style);
        if (graph && a->f.count > 1) {
            Screen_Number(s,49,0,id+1,0);
            Screen_Text(s,55,0,"-");
            Screen_Number(s,61,0,partner(a)+1,0);
            Screen_Relation(s,a->relation.kind);
        } else if (graph) Screen_Text(s,54,0,specs[p->type].name);
        else {
            Screen_Text(s,60,0,"STEP");
            Screen_Text(s,90,0,steps[a->stepIndex]);
        }
    } else if (graph) {
        field(s,0,row,p,p->slot,1);
        Screen_Text(s,45,row,"S:");
        Screen_Text(s,57,row,steps[a->stepIndex]);
        Screen_Text(s,86,row,"15>MENU");
    } else if (row == 7) {
        Screen_Text(s,0,row,"HOLD 15 2S FOR MENU");
    } else {
        int index = (row-1)/2;
        int slot;
        if (index >= a->f.count) return;
        p = &a->f.curve[index];
        if (row%2) {
            Screen_Text(s,0,row,index == id ? ">F" : " F");
            Screen_Number(s,12,row,index+1,0);
            legend(s,22,row,p->style);
            Screen_Text(s,48,row,specs[p->type].name);
        } else {
            for (slot = 0; slot < specs[p->type].count; ++slot)
                field(s,42*slot,row,p,slot,index == id && p->slot == slot);
        }
    }
}

void App_Draw(const App *a, Screen *s, int stage, int edges, int invalid, int dropped)
{
    int row, x;
    int graph = stage == 4 && a->page == GRAPH_PAGE;
    uint8_t old[WIDTH];
    for (row = 0; row < (graph ? 2 : HEIGHT/8); ++row) {
        memcpy(old,s->page[row],WIDTH);
        memset(s->page[row],0,WIDTH);
        if (stage == 2) {
            static const char *const diag[] = {"COUNT","EDGES","BAD","DROP"};
            int values[] = {a->count, edges, invalid, dropped};
            if (!row) Screen_Text(s,0,row,"EC11 TEST");
            if (row >= 2 && row < 6) {
                Screen_Text(s,0,row,diag[row-2]);
                Screen_Number(s,48,row,values[row-2],0);
            }
            if (row == 7) Screen_Text(s,0,row,"RESET TO EXIT");
        } else if (a->page == GRAPH_PAGE || a->page == PARAM_PAGE)
            experiment_row(a,s,row,graph);
        else menu_row(a,s,row);
        for (x = 0; x < WIDTH; ++x) Screen_Changed(s,row,x,old[x]);
    }
    if (graph) Graph_Draw(s,&a->f,&a->relation);
}
