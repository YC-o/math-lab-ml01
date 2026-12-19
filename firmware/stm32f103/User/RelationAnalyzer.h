#ifndef ML01_RELATION_H
#define ML01_RELATION_H
#include "FunctionManager.h"
#include <stdint.h>

enum { POINT_UNIT = 65536 };
typedef enum { DISJOINT, ONE_POINT, TWO_POINTS, COINCIDENT } RelationKind;
typedef struct { int32_t x, y; } Point;
typedef struct {
    RelationKind kind;
    int64_t delta;
    int count;
    Point point[2];
} Relation;

void Relation_Analyze(const Functions *f, Relation *out);
#endif
