#ifndef ML01_BOARD_H
#define ML01_BOARD_H
#include <stdint.h>
typedef struct { int edges, invalid, dropped; } Diagnostics;
void Board_Init(void);
uint32_t Board_Millis(void);
int Board_Pop(void);
Diagnostics Board_Read(void);
#endif
