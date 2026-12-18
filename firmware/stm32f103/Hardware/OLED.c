#include "stm32f10x.h"
#include "OLED.h"
#include "Config.h"
#include <string.h>

/* Software I2C on the course pins. Open drain: SET releases the line. */
#define SCL GPIO_Pin_8
#define SDA GPIO_Pin_9
static Screen sent;
static int valid;

static void pause_bus(void)
{
    /* At least 108 cycles at 72 MHz, with loop overhead. */
    volatile unsigned n;
    for (n = 0; n < 12; ++n) {
        __NOP(); __NOP(); __NOP();
        __NOP(); __NOP(); __NOP();
        __NOP(); __NOP(); __NOP();
    }
}

static void drive(uint16_t pin, int release)
{
    GPIO_WriteBit(GPIOB, pin, release ? Bit_SET : Bit_RESET);
    pause_bus();
}

static int send_byte(uint8_t b)
{
    unsigned mask;
    int ack;
    for (mask = 128; mask; mask >>= 1) {
        drive(SDA, b & mask);
        drive(SCL, 1);
        drive(SCL, 0);
    }
    drive(SDA, 1);
    drive(SCL, 1);
    ack = GPIO_ReadInputDataBit(GPIOB, SCL) && !GPIO_ReadInputDataBit(GPIOB, SDA);
    drive(SCL, 0);
    return ack;
}

static int write_block(uint8_t control, const uint8_t *data, unsigned size)
{
    int ok;
    drive(SDA, 1);
    drive(SCL, 1);
    if ((GPIOB->IDR & (SCL | SDA)) != (SCL | SDA)) return 0;
    drive(SDA, 0);
    drive(SCL, 0);
    ok = send_byte(OLED_ADDRESS << 1) && send_byte(control);
    while (ok && size) {
        ok = send_byte(*data++);
        --size;
    }
    drive(SDA, 0);
    drive(SCL, 1);
    drive(SDA, 1);
    return ok;
}

int OLED_Init(void)
{
    GPIO_InitTypeDef gpio;
    /* SSD1306, 128x64, charge pump, page addressing. Keep dark until first frame. */
    static const uint8_t init[] = {
        0xAE, 0xD5,0x80, 0xA8,63, 0xD3,0, 0x40, 0xA1,0xC8, 0xDA,0x12,
        0x81,0x7F, 0xD9,0xF1, 0xDB,0x30, 0xA4,0xA6, 0x8D,0x14, 0x20,2
    };
    valid = 0;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    gpio.GPIO_Pin = SCL | SDA;
    gpio.GPIO_Mode = GPIO_Mode_Out_OD;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_SetBits(GPIOB, gpio.GPIO_Pin);
    GPIO_Init(GPIOB, &gpio);
    return write_block(0, init, sizeof(init));
}

int OLED_Show(const Screen *frame)
{
    int p;
    static const uint8_t on = 0xAF;
    for (p = 0; p < HEIGHT/8; ++p) {
        const uint8_t *src = frame->page[p];
        uint8_t *old = sent.page[p];
        int left = 0, right = WIDTH-1;
        uint8_t cursor[3];
        if (valid) {
            while (left < WIDTH && src[left] == old[left]) ++left;
            if (left == WIDTH) continue;
            while (right > left && src[right] == old[right]) --right;
        }
        cursor[0] = (uint8_t)(0xB0 | p);
        cursor[1] = (uint8_t)(left & 15);
        cursor[2] = (uint8_t)(0x10 | (left >> 4));
        if (!write_block(0, cursor, 3) ||
            !write_block(0x40, src + left, right - left + 1)) {
            valid = 0;
            return 0;
        }
        memcpy(old + left, src + left, right - left + 1);
    }
    if (!valid && !write_block(0, &on, 1)) return 0;
    valid = 1;
    return 1;
}
