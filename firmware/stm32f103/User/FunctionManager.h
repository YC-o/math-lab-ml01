#ifndef ML01_FUNCTIONS_H
#define ML01_FUNCTIONS_H

enum { F1, F2, FUNCTION_COUNT, PARAM_COUNT = 3, COEFF_LIMIT = 999 };
typedef struct { int a, h, k; } Parabola; /* signed hundredths */
typedef struct { Parabola curve[FUNCTION_COUNT]; } Functions;
void Functions_Init(Functions *f);
void Functions_Adjust(Functions *f, int selected, int slot, int delta);
#endif
