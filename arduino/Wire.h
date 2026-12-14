#pragma once

#include <stdint.h>
#include <stddef.h>

// Uno 主机模式。收发复用同一个缓冲区，一次只允许一个任务使用总线。
class TwoWire {
public:
    void begin();
    void beginTransmission(uint8_t address);
    size_t write(uint8_t value);
    uint8_t endTransmission(bool stop = true);
    uint8_t requestFrom(uint8_t address, uint8_t count, bool stop = true);
    int available() const { return length - cursor; }
    int read() { return available() ? data[cursor++] : -1; }

private:
    uint8_t data[32], address, length, cursor;
    bool overflow;
};

extern TwoWire Wire;
