#pragma once

#include <stdint.h>

class SoftUart {
public:
    SoftUart(uint8_t rx, uint8_t tx) : rxPin(rx), txPin(tx) {}
    void begin(long baud);
    bool ready() const { return started; }
    int available() const;
    int read();
    uint8_t write(uint8_t data);
    void receiveEdge();
    uint8_t sampleRx() const;
    void pushByte(uint8_t data);

private:
    void enqueue(uint8_t data);
    uint8_t rxPin, txPin;
    bool started = false;
    uint8_t halfBitOcr = 12;
    uint16_t bitUs = 104;
    static const uint8_t capacity = 8;
    volatile uint8_t buffer[capacity];
    volatile uint8_t head = 0, tail = 0;
};

extern "C" void soft_uart_abort_rx(void);
