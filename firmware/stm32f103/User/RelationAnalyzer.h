#ifndef ML01_RELATION_H
#define ML01_RELATION_H
#include "FunctionManager.h"
#include <stdint.h>

typedef enum { DISJOINT, ONE_POINT, TWO_POINTS, THREE_POINTS,
               COINCIDENT, PUNCTURED } RelationKind;
typedef struct { double x, y; } Point;
typedef struct {
    RelationKind kind;
    int count;
    Point point[3]; /* distinct isolated points in ascending x */
} Relation;
void Relation_Analyze(const Function *p, const Function *q, Relation *out);
#endif
