#include "DFRobotDFPlayerMini.h"

#include <Arduino.h>

bool DFRobotDFPlayerMini::begin(SoftwareSerial &serial, bool ack, bool reset)
{
    // 无应答模式只能确认串口已初始化，无法探测 SD 卡或播放器在线状态。
    port = (!ack && !reset && serial.ready()) ? &serial : nullptr;
    return port != nullptr;
}

void DFRobotDFPlayerMini::send(uint8_t command, uint16_t argument)
{
    if (!port) return;

    // 帧头、版本、长度、命令、应答位、两字节参数、两字节校验和、帧尾。
    uint8_t frame[10] = {0x7E, 0xFF, 0x06, command, 0,
                         uint8_t(argument >> 8), uint8_t(argument), 0, 0, 0xEF};
    uint16_t checksum = 0;
    for (uint8_t i = 1; i <= 6; ++i) checksum -= frame[i];
    frame[7] = checksum >> 8;
    frame[8] = checksum;
    for (uint8_t byte : frame) port->write(byte);
    delay(10);
}
