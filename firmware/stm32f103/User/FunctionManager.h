#ifndef ML01_FUNCTIONS_H
#define ML01_FUNCTIONS_H

/* All five coefficients are signed hundredths. */
enum { QUADRATIC, LINE, FUNCTION_COUNT, COEFF_LIMIT = 999 };
typedef struct { int a, b, c, k, m; } Functions;
void Functions_Init(Functions *f);
int Functions_Slots(int selected);
void Functions_Adjust(Functions *f, int selected, int slot, int delta);
#endif
