#pragma once

#include "SoftwareSerial.h"

class DFRobotDFPlayerMini {
public:
    // 本草图只使用不请求应答、不复位的发送模式。
    bool begin(SoftwareSerial &serial, bool ack, bool reset);
    void next() { send(0x01); }
    void play(uint16_t track) { send(0x03, track); }
    void volume(uint8_t level) { send(0x06, level > 30 ? 30 : level); }
    void start() { send(0x0D); }
    void pause() { send(0x0E); }

private:
    SoftwareSerial *port = nullptr;
    void send(uint8_t command, uint16_t argument = 0);
};
