#ifndef ML01_FUNCTIONS_H
#define ML01_FUNCTIONS_H

enum { MAX_FUNCTIONS = 3, MAX_PARAMS = 3, COEFF_LIMIT = 999 };
typedef enum { LINEAR, QUADRATIC, INVERSE, TYPE_COUNT } FunctionType;
typedef enum { SOLID, DASH, DOT } Style;
typedef struct {
    FunctionType type;
    int value[MAX_PARAMS]; /* hundredths, in label order */
    int slot, visible;
    Style style;
} Function;
/* Stable identity = array index + 1. Count is set by the experiment wizard. */
typedef struct { int count; Function curve[MAX_FUNCTIONS]; } Functions;
typedef struct { const char *name, *labels; int count; } FunctionSpec;
extern const FunctionSpec specs[TYPE_COUNT];
void Functions_Create(Functions *f, int count, const FunctionType types[]);
int Function_Adjust(Function *p, int delta);
void Function_Select(Function *p, int direction);
int Function_Ink(Style style, int position);
#endif
