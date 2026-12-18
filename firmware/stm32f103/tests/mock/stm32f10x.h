#ifndef ML01_MOCK_H
#define ML01_MOCK_H
#include <stdint.h>
typedef struct { unsigned IDR; } GPIO_TypeDef;
typedef struct { unsigned GPIO_Pin, GPIO_Mode, GPIO_Speed; } GPIO_InitTypeDef;
extern GPIO_TypeDef port;
#define GPIOB (&port)
enum { Bit_RESET, Bit_SET, GPIO_Pin_8 = 256, GPIO_Pin_9 = 512 };
#define GPIO_Mode_Out_OD 1
#define GPIO_Speed_2MHz 2
#define RCC_APB2Periph_GPIOB 8
#define ENABLE 1
#define __NOP() ((void)0)
void RCC_APB2PeriphClockCmd(unsigned bus, int enabled);
void GPIO_Init(GPIO_TypeDef *gpio, GPIO_InitTypeDef *init);
void GPIO_SetBits(GPIO_TypeDef *gpio, unsigned pins);
void GPIO_WriteBit(GPIO_TypeDef *gpio, unsigned pin, int release);
int GPIO_ReadInputDataBit(GPIO_TypeDef *gpio, unsigned pin);
#endif
