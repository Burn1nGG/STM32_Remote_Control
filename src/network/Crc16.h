#ifndef CRC16_H
#define CRC16_H

#include <cstdint>
#include <cstddef>
#include <QByteArray>

class Crc16 {
public:
    // Calculates CRC16-CCITT-FALSE over a raw byte buffer
    static uint16_t calculate(const uint8_t* data, size_t length);

    // Convenience overload for QByteArray
    static uint16_t calculate(const QByteArray& data);

    // Verify CRC of data against expected CRC
    static bool verify(const uint8_t* data, size_t length, uint16_t expectedCrc);
};

#endif // CRC16_H
