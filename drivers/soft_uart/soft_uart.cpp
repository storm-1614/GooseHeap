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

static SoftUart *volatile receiverB;
static SoftUart *volatile receiverD;


static volatile uint8_t rxState = 0;
static volatile uint8_t rxTick = 0;
static volatile uint8_t rxData = 0;
static SoftUart *volatile rxOwner = 0;
static bool timerReady = false;

extern "C" void soft_uart_abort_rx(void)
{
    TIMSK0 &= (uint8_t)~_BV(OCIE0A);
    TCCR0B = 0;
    TIFR0 = _BV(OCF0A);
    rxState = 0;
    rxOwner = 0;
    PCIFR = _BV(PCIF0) | _BV(PCIF2);
}

ISR(PCINT0_vect)
{
    if (receiverB) receiverB->receiveEdge();
}

ISR(PCINT2_vect)
{
    if (receiverD) receiverD->receiveEdge();
}

ISR(TIMER0_COMPA_vect)
{
    SoftUart *rx = rxOwner;
    if (!rx || rxState == 0) {
        TIMSK0 &= (uint8_t)~_BV(OCIE0A);
        TCCR0B = 0;
        rxOwner = 0;
        return;
    }

    uint8_t level = rx->sampleRx();
    uint8_t t = ++rxTick;
    if ((t & 1) == 0)
        return;

    if (t == 1) {
        if (level) {
            rxState = 0;
            rxOwner = 0;
            TIMSK0 &= (uint8_t)~_BV(OCIE0A);
            TCCR0B = 0;
        }
        return;
    }
    if (t >= 3 && t <= 17) {
        if (level) rxData |= (uint8_t)(1U << ((t - 3) >> 1));
    } else if (t >= 19) {
        if (level) rx->pushByte(rxData);
        rxState = 0;
        rxOwner = 0;
        TIMSK0 &= (uint8_t)~_BV(OCIE0A);
        TCCR0B = 0;
    }
}

void SoftUart::begin(long baud)
{
    if (started || rxPin > 13 || txPin > 13 || rxPin == txPin)
        return;
    if (baud == 9600) { bitUs = 104; halfBitOcr = 12; }
    else if (baud == 4800) { bitUs = 208; halfBitOcr = 25; }
    else if (baud == 2400) { bitUs = 417; halfBitOcr = 51; }
    else return;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        SoftUart *volatile &receiver = rxPin < 8 ? receiverD : receiverB;
        if (receiver) return;

        if (!timerReady) {
            TCCR0A = _BV(WGM21); // CTC
            TCCR0B = 0;
            TCNT0 = 0;
            OCR0A = halfBitOcr;
            TIMSK0 &= (uint8_t)~_BV(OCIE0A);
            TIFR0 = _BV(OCF0A);
            timerReady = true;
        }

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

void SoftUart::enqueue(uint8_t data)
{
    uint8_t next = (head + 1) % capacity;
    if (next == tail) return;
    buffer[head] = data;
    head = next;
}

void SoftUart::pushByte(uint8_t data)
{
    enqueue(data);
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

uint8_t SoftUart::sampleRx() const
{
    volatile uint8_t *input = rxPin < 8 ? &PIND : &PINB;
    uint8_t mask = (uint8_t)_BV(rxPin & 7);
    return (*input & mask) ? 1 : 0;
}

void SoftUart::receiveEdge()
{
    if (!started || rxState != 0) return;
    if (sampleRx()) return; 

    rxOwner = this;
    rxTick = 0;
    rxData = 0;
    rxState = 1;

    TCCR0B = 0;
    TCNT0 = 0;
    OCR0A = halfBitOcr;
    TIFR0 = _BV(OCF0A);
    TIMSK0 |= _BV(OCIE0A);
    TCCR0B = _BV(CS01) | _BV(CS00);
}

uint8_t SoftUart::write(uint8_t data)
{
    if (!started) return 0;
    volatile uint8_t *port = txPin < 8 ? &PORTD : &PORTB;
    uint8_t mask = _BV(txPin % 8);
    uint16_t cycles = (uint16_t)(bitUs * 4U);
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        if (rxPin < 8) {
            PCMSK2 &= (uint8_t)~_BV(rxPin);
            PCIFR = _BV(PCIF2);
        } else {
            PCMSK0 &= (uint8_t)~_BV(rxPin - 8);
            PCIFR = _BV(PCIF0);
        }

        uint8_t low = *port & (uint8_t)~mask;
        uint8_t high = low | mask;
        *port = low;
        _delay_loop_2(cycles);
        for (uint8_t i = 0; i < 8; ++i) {
            *port = (data & 1) ? high : low;
            data >>= 1;
            _delay_loop_2(cycles);
        }
        *port = high;

        if (rxPin < 8) {
            PCMSK2 |= _BV(rxPin);
        } else {
            PCMSK0 |= _BV(rxPin - 8);
        }
    }
    _delay_loop_2(cycles);
    return 1;
}
