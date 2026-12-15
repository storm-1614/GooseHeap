#include "Adafruit_NeoPixel.h"
#include <string.h>
#include <avr/pgmspace.h>

#include "drivers/ws2812/ws2812.h"

// 所有灯带实例共享一块静态像素池。当前只有 D8 的 60 颗灯带使用该池。
#ifndef NEOPIXEL_POOL_LEDS
#define NEOPIXEL_POOL_LEDS 60
#endif

static uint8_t pixel_pool[NEOPIXEL_POOL_LEDS * 3];
static uint16_t pixel_pool_used;

Adafruit_NeoPixel::Adafruit_NeoPixel(uint16_t n, int16_t pin, uint16_t type)
    : pixels(0), count(0), brightness(255), pin(0)
{
    if (n == 0 || n > 255 || pin < 0 || pin > 13 || type != (NEO_GRB | NEO_KHZ800))
        return;

    uint16_t bytes = (uint16_t)(n * 3U);
    if (pixel_pool_used + bytes > sizeof(pixel_pool))
        return;

    pixels = pixel_pool + pixel_pool_used;
    pixel_pool_used += bytes;
    count = (uint8_t)n;
    this->pin = (uint8_t)pin;
    clear();
}

bool Adafruit_NeoPixel::begin()
{
    if (!pixels || !count)
        return false;
    ws2812_init(pin);
    return true;
}

void Adafruit_NeoPixel::clear()
{
    if (pixels)
        memset(pixels, 0, (uint16_t)count * 3U);
}

void Adafruit_NeoPixel::setBrightness(uint8_t value)
{
    if (!pixels || brightness == value)
        return;

    // 缓冲区里是已缩放的颜色。亮度改动会损失精度，动画应逐帧重写颜色。
    uint16_t scale = brightness ? (value * 256U + 255U) / brightness : 0;
    uint16_t total = (uint16_t)count * 3U;
    for (uint16_t i = 0; i < total; ++i)
        pixels[i] = (pixels[i] * scale) >> 8;
    brightness = value;
}

void Adafruit_NeoPixel::setPixelColor(uint16_t index, uint32_t rgb)
{
    if (!pixels || index >= count)
        return;

    // 输入 0xRRGGBB，线上的发送顺序是绿、红、蓝。
    uint8_t *p = pixels + index * 3U;
    uint16_t scale = brightness + 1U;
    p[0] = (uint8_t(rgb >> 8) * scale) >> 8;
    p[1] = (uint8_t(rgb >> 16) * scale) >> 8;
    p[2] = (uint8_t(rgb) * scale) >> 8;
}

void Adafruit_NeoPixel::show()
{
    if (!pixels || !count)
        return;
    ws2812_show(pin, pixels, count);
}

static const uint8_t sine8_table[256] PROGMEM = {
    128, 131, 134, 137, 140, 144, 147, 150, 153, 156, 159, 162, 165, 168, 171, 174,
    177, 179, 182, 185, 188, 191, 193, 196, 199, 201, 204, 206, 209, 211, 213, 216,
    218, 220, 222, 224, 226, 228, 230, 232, 234, 235, 237, 239, 240, 241, 243, 244,
    245, 246, 248, 249, 250, 250, 251, 252, 253, 253, 254, 254, 254, 255, 255, 255,
    255, 255, 255, 255, 254, 254, 254, 253, 253, 252, 251, 250, 250, 249, 248, 246,
    245, 244, 243, 241, 240, 239, 237, 235, 234, 232, 230, 228, 226, 224, 222, 220,
    218, 216, 213, 211, 209, 206, 204, 201, 199, 196, 193, 191, 188, 185, 182, 179,
    177, 174, 171, 168, 165, 162, 159, 156, 153, 150, 147, 144, 140, 137, 134, 131,
    128, 125, 122, 119, 116, 112, 109, 106, 103, 100,  97,  94,  91,  88,  85,  82,
     79,  77,  74,  71,  68,  65,  63,  60,  57,  55,  52,  50,  47,  45,  43,  40,
     38,  36,  34,  32,  30,  28,  26,  24,  22,  21,  19,  17,  16,  15,  13,  12,
     11,  10,   8,   7,   6,   6,   5,   4,   3,   3,   2,   2,   2,   1,   1,   1,
      1,   1,   1,   1,   2,   2,   2,   3,   3,   4,   5,   6,   6,   7,   8,  10,
     11,  12,  13,  15,  16,  17,  19,  21,  22,  24,  26,  28,  30,  32,  34,  36,
     38,  40,  43,  45,  47,  50,  52,  55,  57,  60,  63,  65,  68,  71,  74,  77,
     79,  82,  85,  88,  91,  94,  97, 100, 103, 106, 109, 112, 116, 119, 122, 125,
};

uint8_t Adafruit_NeoPixel::sine8(uint8_t x)
{
    return pgm_read_byte(&sine8_table[x]);
}

uint32_t Adafruit_NeoPixel::ColorHSV(uint16_t hue, uint8_t sat, uint8_t val)
{
    uint8_t r, g, b;

    // 将 16 位色相映射到 0..1529：红 0，绿 510，蓝 1020。
    hue = (uint32_t)(hue * 1530UL + 32768UL) / 65536UL;

    if (hue < 510)
    {
        b = 0;
        if (hue < 255)
        {
            r = 255;
            g = hue;
        }
        else
        {
            r = 510 - hue;
            g = 255;
        }
    }
    else if (hue < 1020)
    {
        r = 0;
        if (hue < 765)
        {
            g = 255;
            b = hue - 510;
        }
        else
        {
            g = 1020 - hue;
            b = 255;
        }
    }
    else
    {
        g = 0;
        if (hue < 1275)
        {
            r = hue - 1020;
            b = 255;
        }
        else
        {
            r = 255;
            b = 1530 - hue;
        }
    }

    // 按饱和度与明度缩放，r/g/b 为 0..255。
    uint16_t sv1 = (uint16_t)val * sat;
    uint16_t sv2 = (uint16_t)val * (255 - sat);
    uint32_t r1 = ((uint32_t)sv2 * 255 + (uint32_t)sv1 * r) / 65025UL;
    uint32_t g1 = ((uint32_t)sv2 * 255 + (uint32_t)sv1 * g) / 65025UL;
    uint32_t b1 = ((uint32_t)sv2 * 255 + (uint32_t)sv1 * b) / 65025UL;
    return (r1 << 16) | (g1 << 8) | b1;
}
