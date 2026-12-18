#ifndef ML01_CONFIG_H
#define ML01_CONFIG_H

/* 1 = panel check, 2 = encoder diagnostics, 3 = numbers, 4 = graph */
#ifndef ML_STAGE
#define ML_STAGE 4
#endif
#ifndef OLED_ADDRESS
#define OLED_ADDRESS 0x3C
#endif
/* Calibration defaults, not measured module specifications. */
#ifndef EDGES_PER_CLICK
#define EDGES_PER_CLICK 4
#endif
#ifndef ENCODER_SIGN
#define ENCODER_SIGN 1
#endif
#if ML_STAGE < 1 || ML_STAGE > 4 || (OLED_ADDRESS != 0x3C && OLED_ADDRESS != 0x3D)
#error Invalid stage or seven-bit address
#endif
#if (EDGES_PER_CLICK != 2 && EDGES_PER_CLICK != 4) || (ENCODER_SIGN != 1 && ENCODER_SIGN != -1)
#error Invalid encoder calibration
#endif
#endif
