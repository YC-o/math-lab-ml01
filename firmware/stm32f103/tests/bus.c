/* Reconstruct bus bytes from the actual driver GPIO transitions. No MCU needed. */
#include "stm32f10x.h"
#include "OLED.h"
#include "App.h"
#include "Config.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <time.h>

GPIO_TypeDef port;
static unsigned active, bits, byte, size, nacks, blocks, payload;
static uint8_t block[130], panel[8][128];
static unsigned page, column;
static int on;

void RCC_APB2PeriphClockCmd(unsigned bus, int enabled)
{
    assert(bus == RCC_APB2Periph_GPIOB && enabled);
}
void GPIO_Init(GPIO_TypeDef *gpio, GPIO_InitTypeDef *init)
{
    assert(gpio == &port && init->GPIO_Mode == GPIO_Mode_Out_OD);
}
void GPIO_SetBits(GPIO_TypeDef *gpio, unsigned pins) { gpio->IDR |= pins; }
int GPIO_ReadInputDataBit(GPIO_TypeDef *gpio, unsigned pin)
{
    if (pin == GPIO_Pin_8) return !!(gpio->IDR & pin);
    assert(active && bits == 9 && (gpio->IDR & pin)); /* SDA released for ACK */
    if (nacks) { --nacks; return 1; }
    return 0;
}

static void stop(void)
{
    assert(active && size && block[0] == (OLED_ADDRESS << 1));
    active = 0;
    ++blocks;
    if (size == 1) return; /* address NACK */
    if (block[1] == 0x40) {
        assert(page < 8 && column + size - 2 <= 128);
        memcpy(&panel[page][column], block + 2, size - 2);
        payload += size - 2;
    } else {
        assert(block[1] == 0);
        if (block[2] == 0xAE) on = 0;
        else if (block[2] == 0xAF) on = 1;
        else {
            assert(size == 5 && (block[2] & 0xF8) == 0xB0);
            page = block[2] & 7;
            column = block[3] + ((block[4] & 15u) << 4);
        }
    }
}

void GPIO_WriteBit(GPIO_TypeDef *gpio, unsigned pin, int release)
{
    unsigned before = gpio->IDR;
    if (release) gpio->IDR |= pin;
    else gpio->IDR &= ~pin;
    if (before == gpio->IDR) return;
    if (pin == GPIO_Pin_9 && (before & GPIO_Pin_8)) {
        if (release) stop();
        else {
            assert(!active);
            active = 1;
            bits = byte = size = 0;
        }
    }
    if (pin == GPIO_Pin_8 && active) {
        if (release) {
            if (++bits <= 8) byte = (byte << 1) | !!(before & GPIO_Pin_9);
        } else if (bits == 9) {
            assert(size < sizeof(block));
            block[size++] = (uint8_t)byte;
            bits = byte = 0;
        }
    }
}

int main(void)
{
    Screen s;
    unsigned old;
    nacks = 1;
    assert(!OLED_Init());
    assert(OLED_Init() && !on);
    Screen_Check(&s, 0);
    assert(OLED_Show(&s) && on && payload == 1024);
    assert(!memcmp(panel,s.page,sizeof panel));
    old = blocks;
    assert(OLED_Show(&s) && blocks == old);
    s.page[7][127] ^= 128;
    Screen_Changed(&s, 7, 127, panel[7][127]);
    assert(OLED_Show(&s) && payload == 1025 && !memcmp(panel,s.page,sizeof panel));
    s.page[2][54] ^= 1;
    Screen_Changed(&s, 2, 54, panel[2][54]);
    nacks = 1;
    assert(!OLED_Show(&s));
    assert(OLED_Init() && OLED_Show(&s) && on);
    assert(payload == 2049 && !memcmp(panel,s.page,sizeof panel));
    {
        App app;
        int i;
        App_Init(&app);
        for (i = 0; i < 48; ++i) {
            App_Input(&app, i%13 == 1 ? TOGGLE_PAGE : i%11 == 0 ? SWITCH_FUNCTION : i%5 == 0 ? ADVANCE_PARAM : RIGHT);
            App_Draw(&app, &s, 4, 0, 0, 0);
            assert(OLED_Show(&s) && !memcmp(panel, s.page, sizeof panel));
            old = blocks;
            App_Draw(&app, &s, 4, 0, 0, 0);
            assert(OLED_Show(&s) && old == blocks);
        }
        App_Draw(&app, &s, 2, 10, 0, 0);
        assert(OLED_Show(&s) && !memcmp(panel, s.page, sizeof panel));
        old = payload;
        App_Draw(&app, &s, 2, 11, 0, 0);
        assert(OLED_Show(&s) && !memcmp(panel, s.page, sizeof panel));
        assert(payload > old && payload-old <= 5);
    }
    {
        App a;
        int i;
        clock_t start;
        App_Init(&a);
        App_Input(&a,PRESS);
        App_Input(&a,LEFT);
        App_Input(&a,PRESS);
        App_Input(&a,RIGHT);
        App_Input(&a,PRESS);
        App_Input(&a,LEFT);
        App_Input(&a,PRESS);
        App_Input(&a,PRESS);
        assert(a.page == GRAPH_PAGE && a.f.count == 3);
        App_Draw(&a,&s,4,0,0,0);
        assert(OLED_Show(&s));
        old = payload;
        App_Input(&a,PRESS);
        App_Draw(&a,&s,4,0,0,0);
        assert(OLED_Show(&s) && payload-old < 24);
        printf("step payload: %u bytes\n",payload-old);
        old = payload;
        App_Input(&a,RIGHT);
        App_Draw(&a,&s,4,0,0,0);
        assert(OLED_Show(&s) && payload-old < 512);
        printf("graph adjustment payload: %u bytes\n",payload-old);
        App_Input(&a,TOGGLE_PAGE);
        App_Draw(&a,&s,4,0,0,0);
        assert(OLED_Show(&s));
        old = payload;
        App_Input(&a,RIGHT);
        App_Draw(&a,&s,4,0,0,0);
        assert(OLED_Show(&s) && payload-old <= 30);
        printf("parameter adjustment payload: %u bytes\n",payload-old);
        App_Input(&a,TOGGLE_PAGE);
        App_Draw(&a,&s,4,0,0,0);
        assert(OLED_Show(&s) && !memcmp(panel,s.page,sizeof panel));
        {
            unsigned total = 0, peak = 0;
            int j;
            /* Measure data bytes while editing all three curves and focusing
               each pair. Require the physical driver stream to match RAM. */
            for (j = 0; j < 3; ++j) {
                for (i = 0; i < 100; ++i) {
                    unsigned bytes;
                    old = payload;
                    App_Input(&a,i%20 < 10 ? LEFT : RIGHT);
                    App_Draw(&a,&s,4,0,0,0);
                    assert(OLED_Show(&s) && !memcmp(panel,s.page,sizeof panel));
                    bytes = payload-old;
                    total += bytes;
                    if (peak < bytes) peak = bytes;
                }
                App_Input(&a,SWITCH_FUNCTION);
                App_Draw(&a,&s,4,0,0,0);
                assert(OLED_Show(&s) && !memcmp(panel,s.page,sizeof panel));
            }
            printf("300 graph edits, data mean %.2f peak %u bytes\n",total/300.0,peak);
        }
        start = clock();
        for (i = 0; i < 50000; ++i) {
            App_Input(&a,i%2 ? LEFT : RIGHT);
            App_Draw(&a,&s,4,0,0,0);
        }
        printf("host edit + redraw (no I2C): %.2f us/frame\n",
               (clock()-start)*1000000.0/CLOCKS_PER_SEC/50000);
    }
    puts("simulated I2C: ACK, retry, full, unchanged and last pixel OK");
    return 0;
}
