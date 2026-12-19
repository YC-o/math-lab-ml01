#ifndef ML01_RELATION_H
#define ML01_RELATION_H
#include "FunctionManager.h"
#include <stdint.h>

enum { POINT_UNIT = 65536 };
typedef enum {
    TWO_POINTS, TANGENT, DISJOINT, LINE_CROSS, PARALLEL, COINCIDENT
} RelationKind;

typedef struct { int32_t x, y; } Point; /* signed Q16.16 */
typedef struct {
    RelationKind kind;
    int32_t delta; /* 10000 * discriminant, only meaningful for a != 0 */
    int count;     /* isolated real points, zero for coincidence */
    Point point[2]; /* ascending x */
} Relation;

void Relation_Analyze(const Functions *f, Relation *out);
#endif
