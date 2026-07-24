#include "Crc16.h"

uint16_t Crc16::calculate(const uint8_t* data, size_t length) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < length; ++i) {
        crc ^= static_cast<uint16_t>(data[i]) << 8;
        for (int bit = 0; bit < 8; ++bit) {
            if (crc & 0x8000) {
                crc = (crc << 1) ^ 0x1021;
            } else {
                crc <<= 1;
            }
        }
    }
    return crc;
}

uint16_t Crc16::calculate(const QByteArray& data) {
    return calculate(reinterpret_cast<const uint8_t*>(data.constData()), static_cast<size_t>(data.size()));
}

bool Crc16::verify(const uint8_t* data, size_t length, uint16_t expectedCrc) {
    return calculate(data, length) == expectedCrc;
}
