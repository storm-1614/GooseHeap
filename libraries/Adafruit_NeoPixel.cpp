#include "Adafruit_NeoPixel.h"
#include <string.h>

#include "drivers/ws2812/ws2812.h"

Adafruit_NeoPixel::Adafruit_NeoPixel(uint16_t n, int16_t pin, uint16_t type)
    : count(0), brightness(255)
{
    if (n <= capacity && pin == 5 && type == (NEO_GRB | NEO_KHZ800))
        count = n;
    clear();
}

bool Adafruit_NeoPixel::begin()
{
    if (!count)
        return false;
    ws2812_init();
    return true;
}

void Adafruit_NeoPixel::clear()
{
    memset(pixels, 0, sizeof pixels);
}

void Adafruit_NeoPixel::setBrightness(uint8_t value)
{
    if (brightness == value)
        return;

    // 缓冲区里是已缩放的颜色。亮度改动会损失精度，动画应逐帧重写颜色。
    uint16_t scale = brightness ? (value * 256U + 255U) / brightness : 0;
    for (uint8_t i = 0; i < count * 3; ++i)
        pixels[i] = (pixels[i] * scale) >> 8;
    brightness = value;
}

void Adafruit_NeoPixel::setPixelColor(uint16_t index, uint32_t rgb)
{
    if (index >= count)
        return;

    // 输入 0xRRGGBB，线上的发送顺序是绿、红、蓝。
    uint8_t *p = pixels + index * 3;
    uint16_t scale = brightness + 1U;
    p[0] = (uint8_t(rgb >> 8) * scale) >> 8;
    p[1] = (uint8_t(rgb >> 16) * scale) >> 8;
    p[2] = (uint8_t(rgb) * scale) >> 8;
}

void Adafruit_NeoPixel::show()
{
    ws2812_show(pixels, count);
}
