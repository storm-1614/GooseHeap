#pragma once

#include <stdint.h>

enum { NEO_GRB = 0x52, NEO_KHZ800 = 0 };

// Uno 专用子集：D5、GRB、800 kHz。固定缓冲区避免在小内存上使用堆。
class Adafruit_NeoPixel
{
public:
    Adafruit_NeoPixel(uint16_t count, int16_t pin, uint16_t type);
    bool begin();
    void clear();
    void setBrightness(uint8_t value);
    void setPixelColor(uint16_t index, uint32_t rgb);
    void show();

private:
    static const uint8_t capacity = 30;
    uint8_t count;
    uint8_t brightness;
    uint8_t pixels[3 * capacity];
};
