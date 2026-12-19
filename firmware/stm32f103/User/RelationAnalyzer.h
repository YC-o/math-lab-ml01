#ifndef ML01_RELATION_H
#define ML01_RELATION_H
#include "FunctionManager.h"
#include <stdint.h>

typedef enum { DISJOINT, ONE_POINT, TWO_POINTS, COINCIDENT } RelationKind;
typedef struct { double x, y; } Point;
typedef struct {
    RelationKind kind;
    int64_t delta; /* quarter discriminant in t = 100*x */
    int count;
    Point point[2]; /* first count entries, ascending x */
} Relation;

void Relation_Analyze(const Functions *f, Relation *out);
#endif
