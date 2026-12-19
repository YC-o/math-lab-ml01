#include "stm32f10x.h"
#include "Board.h"
#include "Encoder.h"
#include "Key.h"
#include "App.h"

#define LINES (EXTI_Line0 | EXTI_Line1)
#define PAGE_KEY_PIN GPIO_Pin_15
#define CAPACITY 64
static Encoder encoder;
static Key key, pageKey;
static volatile Diagnostics stats;
static volatile uint32_t millis;
static volatile int8_t queue[CAPACITY];
static volatile unsigned head, tail;

/* All three IRQs have the same priority, so producers never nest.
   The main loop alone moves tail. Publish head only after writing data. */
static void push(int event)
{
    unsigned next = (head + 1) % CAPACITY;
    if (next == tail) {
        if (stats.dropped < 999999) ++stats.dropped;
        return;
    }
    queue[head] = (int8_t)event;
    head = next;
}

int Board_Pop(void)
{
    int event;
    if (tail == head) return NONE;
    event = queue[tail];
    tail = (tail + 1) % CAPACITY;
    return event;
}

uint32_t Board_Millis(void) { return millis; }

Diagnostics Board_Read(void)
{
    Diagnostics copy;
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    copy = stats;
    __set_PRIMASK(mask);
    return copy;
}

void SysTick_Handler(void)
{
    uint32_t pins = GPIOB->IDR;
    int event = Key_Poll(&key, !(pins & GPIO_Pin_11));
    ++millis;
    if (event == KEY_DOWN && millis < 100) key.turned = 1; /* consume boot hold */
    if (event != NONE) push(event);
    event = Key_PagePoll(&pageKey, !(pins & PAGE_KEY_PIN));
    if (millis < 100 && pageKey.pressed) pageKey.turned = 1;
    if (event != NONE) push(event);
}

static uint8_t read_ab(void)
{
    uint32_t pins = GPIOB->IDR;  /* sample both pins in one read */
    return (uint8_t)(((pins & 1) << 1) | ((pins >> 1) & 1));
}

static void edge(void)
{
    int event;
    if (!(EXTI->PR & LINES)) return;
    EXTI_ClearITPendingBit(LINES);
    event = Encoder_Update(&encoder, read_ab());
    stats.edges = encoder.edges;
    stats.invalid = encoder.invalid;
    if (event) push(Key_Turn(&key, event));
}

void EXTI0_IRQHandler(void) { edge(); }
void EXTI1_IRQHandler(void) { edge(); }

void Board_Init(void)
{
    GPIO_InitTypeDef gpio;
    EXTI_InitTypeDef exti;
    SystemCoreClockUpdate();
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO, ENABLE);
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    gpio.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | PAGE_KEY_PIN | GPIO_Pin_11;
    GPIO_Init(GPIOB, &gpio);
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOB, GPIO_PinSource0);
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOB, GPIO_PinSource1);
    exti.EXTI_Line = LINES;
    exti.EXTI_Mode = EXTI_Mode_Interrupt;
    exti.EXTI_Trigger = EXTI_Trigger_Rising_Falling;
    exti.EXTI_LineCmd = ENABLE;
    EXTI_Init(&exti);
    EXTI_ClearITPendingBit(LINES);
    Encoder_Init(&encoder, read_ab());
    NVIC_SetPriority(EXTI0_IRQn, 4);
    NVIC_SetPriority(EXTI1_IRQn, 4);
    NVIC_EnableIRQ(EXTI0_IRQn);
    NVIC_EnableIRQ(EXTI1_IRQn);
    SysTick_Config(SystemCoreClock / 1000);
    NVIC_SetPriority(SysTick_IRQn, 4);
}
