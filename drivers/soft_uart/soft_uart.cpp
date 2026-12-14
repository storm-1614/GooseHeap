#include "soft_uart.h"

#include <avr/interrupt.h>
#include <util/atomic.h>
#include <util/delay.h>
extern "C" {
#include "drivers/gpio/gpio.h"
}

#if F_CPU != 16000000UL
#error "SoftUart requires a 16 MHz Uno"
#endif

// 两个引脚变化中断分别处理 D2 和 D10，后启动的播放器不会抢走语音输入。
static SoftUart *volatile receiverB;
static SoftUart *volatile receiverD;

ISR(PCINT0_vect)
{
    if (receiverB) receiverB->receiveEdge();
}

ISR(PCINT2_vect)
{
    if (receiverD) receiverD->receiveEdge();
}

void SoftUart::begin(long baud)
{
    if (started || baud != 9600 || rxPin > 13 || txPin > 13 || rxPin == txPin)
        return;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        SoftUart *volatile &receiver = rxPin < 8 ? receiverD : receiverB;
        if (receiver) return;
        receiver = this;
        gpio_write(txPin, GPIO_HIGH);
        gpio_mode(txPin, GPIO_OUTPUT);
        gpio_mode(rxPin, GPIO_INPUT_PULLUP);
        if (rxPin < 8) {
            PCMSK2 |= _BV(rxPin);
            PCICR |= _BV(PCIE2);
        } else {
            PCMSK0 |= _BV(rxPin - 8);
            PCICR |= _BV(PCIE0);
        }
    }
    started = true;
}

// 单生产者（中断）与单消费者（草图），各自只写一个 8 位下标。
void SoftUart::enqueue(uint8_t data)
{
    uint8_t next = (head + 1) % capacity;
    if (next == tail) return;
    buffer[head] = data;
    head = next;
}

int SoftUart::available() const
{
    return (capacity + head - tail) % capacity;
}

int SoftUart::read()
{
    if (head == tail) return -1;
    uint8_t data = buffer[tail];
    tail = (tail + 1) % capacity;
    return data;
}

void SoftUart::receiveEdge()
{
    volatile uint8_t *input = rxPin < 8 ? &PIND : &PINB;
    uint8_t mask = _BV(rxPin % 8);
    if (*input & mask) return;

    // 起始位下降沿后约 1.5 位采第一位，之后每隔一位采样。
    // 每位约 104 微秒，延时已给循环和中断入口留出余量。
    _delay_us(150);
    uint8_t data = 0;
    for (uint8_t i = 0; i < 8; ++i) {
        data >>= 1;
        if (*input & mask) data |= 0x80;
        _delay_us(103);
    }
    // 丢弃本字节内部各次跳变的中断标记，检查停止位。
    PCIFR = rxPin < 8 ? _BV(PCIF2) : _BV(PCIF0);
    if (*input & mask) enqueue(data);
}

uint8_t SoftUart::write(uint8_t data)
{
    if (!started) return 0;
    volatile uint8_t *port = txPin < 8 ? &PORTD : &PORTB;
    uint8_t mask = _BV(txPin % 8);
    // 只在起始位和数据位期间屏蔽中断，停止位允许调度器运行。
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        uint8_t low = *port & ~mask;
        uint8_t high = low | mask;
        *port = low;
        _delay_us(104);
        for (uint8_t i = 0; i < 8; ++i) {
            *port = (data & 1) ? high : low;
            data >>= 1;
            _delay_us(103.5);
        }
        *port = high;
    }
    _delay_us(104);
    return 1;
}
