#pragma once

#include "Wire.h"

enum {
    APDS9960_UP = 1, APDS9960_DOWN, APDS9960_LEFT, APDS9960_RIGHT
};
enum {
    APDS9960_GGAIN_1, APDS9960_GGAIN_2, APDS9960_GGAIN_4, APDS9960_GGAIN_8
};

class Adafruit_APDS9960 {
public:
    bool begin();
    void enableGesture(bool enable = true);
    void setGestureGain(uint8_t gain);
    uint8_t readGesture();
private:
    bool enabled = false;
    int8_t vertical = 0, horizontal = 0;
};
