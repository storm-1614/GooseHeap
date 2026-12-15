#pragma once

#include <stdint.h>

enum { NEO_GRB = 0x52, NEO_KHZ800 = 0 };

// Uno 专用子集：GRB、800 kHz，支持 D0-D13。
// 像素缓冲区来自共享静态池，避免在小内存上使用堆，也不再按最大灯数浪费每个实例的空间。
class Adafruit_NeoPixel
{
public:
    Adafruit_NeoPixel(uint16_t count, int16_t pin, uint16_t type);
    bool begin();
    bool isValid() const { return pixels && count; }
    void clear();
    void setBrightness(uint8_t value);
    void setPixelColor(uint16_t index, uint32_t rgb);
    void show();

    static uint8_t sine8(uint8_t x);
    static uint32_t ColorHSV(uint16_t hue, uint8_t sat, uint8_t val);

private:
    uint8_t *pixels;
    uint8_t count;
    uint8_t brightness;
    uint8_t pin;
};
