#include "Adafruit_APDS9960.h"

namespace {
const uint8_t address = 0x39;
enum Register {
    ENABLE = 0x80, ID = 0x92, GPENTH = 0xa0, GEXTH = 0xa1,
    GCONF1 = 0xa2, GCONF2 = 0xa3, GPULSE = 0xa6, GCONF3 = 0xaa,
    GCONF4 = 0xab, GFLVL = 0xae, GFIFO_U = 0xfc
};

bool writeReg(uint8_t reg, uint8_t value)
{
    Wire.beginTransmission(address);
    Wire.write(reg);
    Wire.write(value);
    return Wire.endTransmission() == 0;
}

bool fetch(uint8_t reg, uint8_t count)
{
    Wire.beginTransmission(address);
    Wire.write(reg);
    return Wire.endTransmission(false) == 0 &&
           Wire.requestFrom(address, count) == count;
}

// 两侧光电二极管依次收到反射光，差值出现反向变化才算一次滑动。
uint8_t detect(int difference, int8_t &previous, uint8_t negative, uint8_t positive)
{
    if (difference >= -13 && difference <= 13) return 0;
    int8_t sign = difference > 0 ? 1 : -1;
    if (previous == -sign) return sign < 0 ? negative : positive;
    previous = sign;
    return 0;
}
}

bool Adafruit_APDS9960::begin()
{
    Wire.begin();
    enabled = false;
    if (!fetch(ID, 1) || Wire.read() != 0xab) return false;
    return writeReg(ENABLE, 0) &&
           writeReg(GPENTH, 50) && writeReg(GEXTH, 30) &&
           writeReg(GCONF1, 0x40) && // FIFO 阈值为四组
           writeReg(GCONF2, APDS9960_GGAIN_4 << 5) &&
           writeReg(GPULSE, 0xc9) && // 10 个 32 微秒脉冲
           writeReg(GCONF3, 0) && writeReg(ENABLE, 1);
}

void Adafruit_APDS9960::enableGesture(bool enable)
{
    vertical = horizontal = 0;
    // 清空 FIFO，打开电源、接近检测和手势检测。
    bool ok = writeReg(GCONF4, 0x04) && writeReg(ENABLE, enable ? 0x45 : 1);
    enabled = enable && ok;
}

void Adafruit_APDS9960::setGestureGain(uint8_t gain)
{
    if (gain <= APDS9960_GGAIN_8) writeReg(GCONF2, gain << 5);
}

uint8_t Adafruit_APDS9960::readGesture()
{
    if (!enabled || !fetch(GFLVL, 1)) return 0;
    uint8_t count = Wire.read();
    if (!count || count > 32) {
        vertical = horizontal = 0;
        return 0;
    }

    // 每组四字节。分批读取，避免在任务栈上分配 128 字节。
    uint8_t direction = 0;
    while (count) {
        uint8_t batch = count > 8 ? 8 : count;
        if (!fetch(GFIFO_U, batch * 4)) break;
        count -= batch;
        while (batch--) {
            int up = Wire.read(), down = Wire.read();
            int left = Wire.read(), right = Wire.read();
            if (!direction) direction = detect(up - down, vertical, APDS9960_UP, APDS9960_DOWN);
            if (!direction) direction = detect(left - right, horizontal, APDS9960_LEFT, APDS9960_RIGHT);
        }
    }
    if (direction) vertical = horizontal = 0;
    return direction;
}
