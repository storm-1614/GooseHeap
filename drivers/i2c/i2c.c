#include "i2c.h"

#include <avr/io.h>
#include <util/twi.h>

// 轮询时保留中断，让内核继续调度。总线故障时放弃本次操作。
static uint8_t step(uint8_t flags)
{
    TWCR = _BV(TWINT) | _BV(TWEN) | flags;
    uint16_t budget = 10000;
    while (!(TWCR & _BV(TWINT))) {
        if (--budget == 0) {
            TWCR = 0;
            return 0xff;
        }
    }
    return TW_STATUS;
}

static bool finish(void)
{
    TWCR = _BV(TWEN) | _BV(TWINT) | _BV(TWSTO);
    uint16_t budget = 10000;
    while (TWCR & _BV(TWSTO)) {
        if (--budget == 0) {
            TWCR = 0;
            return false;
        }
    }
    return true;
}

// 与 Wire 的错误码一致，地址无应答返回 2，其余总线错误返回 4。
static uint8_t start(uint8_t address, bool reading)
{
    uint8_t status = step(_BV(TWSTA));
    if (status != TW_START && status != TW_REP_START) return 4;
    TWDR = (address << 1) | reading;
    status = step(0);
    if (status == (reading ? TW_MR_SLA_ACK : TW_MT_SLA_ACK)) return 0;
    return status == (reading ? TW_MR_SLA_NACK : TW_MT_SLA_NACK) ? 2 : 4;
}

void i2c_init(void)
{
    PORTC |= _BV(PC4) | _BV(PC5);
    TWSR = 0;
    TWBR = (F_CPU / 100000UL - 16) / 2;
    TWCR = _BV(TWEN);
}

uint8_t i2c_write(uint8_t address, const uint8_t *data, uint8_t count, bool stop)
{
    uint8_t error = start(address, false);
    for (uint8_t i = 0; !error && i < count; ++i) {
        TWDR = data[i];
        uint8_t status = step(0);
        if (status != TW_MT_DATA_ACK)
            error = status == TW_MT_DATA_NACK ? 3 : 4;
    }
    if ((stop || error) && !finish()) return 4;
    return error;
}

uint8_t i2c_read(uint8_t target, uint8_t *data, uint8_t count, bool stop)
{
    if (!count) return 0;
    uint8_t length = 0;
    bool error = start(target, true) != 0;
    while (!error && length < count) {
        bool last = length + 1 == count;
        uint8_t status = step(last ? 0 : _BV(TWEA));
        error = status != (last ? TW_MR_DATA_NACK : TW_MR_DATA_ACK);
        if (!error) data[length++] = TWDR;
    }
    if ((stop || error) && !finish()) length = 0;
    return length;
}
