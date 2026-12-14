#pragma once

#include <stdint.h>

// Uno 16 MHz、9600 波特、8N1。PORTB 和 PORTD 各支持一路接收。
class SoftUart {
public:
    SoftUart(uint8_t rx, uint8_t tx) : rxPin(rx), txPin(tx) {}
    void begin(long baud);
    bool ready() const { return started; }
    int available() const;
    int read();
    uint8_t write(uint8_t data);
    void receiveEdge();

private:
    void enqueue(uint8_t data);
    uint8_t rxPin, txPin;
    bool started = false;
    static const uint8_t capacity = 16;
    volatile uint8_t buffer[capacity];
    volatile uint8_t head = 0, tail = 0;
};
