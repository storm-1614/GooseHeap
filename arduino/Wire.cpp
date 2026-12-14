#include "Wire.h"
#include "drivers/i2c/i2c.h"

TwoWire Wire;

void TwoWire::begin()
{
    cursor = length = 0;
    overflow = false;
    i2c_init();
}

void TwoWire::beginTransmission(uint8_t target)
{
    address = target;
    cursor = length = 0;
    overflow = false;
}

size_t TwoWire::write(uint8_t value)
{
    if (length == sizeof(data)) {
        overflow = true;
        return 0;
    }
    data[length++] = value;
    return 1;
}

uint8_t TwoWire::endTransmission(bool stop)
{
    uint8_t count = length;
    length = cursor = 0;
    if (overflow) return 1;
    return i2c_write(address, data, count, stop);
}

uint8_t TwoWire::requestFrom(uint8_t target, uint8_t count, bool stop)
{
    cursor = 0;
    if (count > sizeof(data)) count = sizeof(data);
    length = i2c_read(target, data, count, stop);
    return length;
}
