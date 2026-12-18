#ifndef ML01_ENCODER_H
#define ML01_ENCODER_H
#include <stdint.h>
typedef struct {
    uint8_t previous;
    int partial;
    int edges;
    int invalid;
} Encoder;
void Encoder_Init(Encoder *e, uint8_t initial);
int Encoder_Update(Encoder *e, uint8_t ab);
#endif
