#ifndef PACKETBUILDER_H
#define PACKETBUILDER_H

#include "Protocol.h"
#include <QByteArray>
#include <variant>
#include <string>

class PacketBuilder {
public:
    // Build raw packet byte array from components
    static QByteArray buildPacket(Protocol::PacketType type, uint16_t varId, const QByteArray& payload = QByteArray());

    // Utility helpers for specific packet types
    static QByteArray buildHeartbeat();
    static QByteArray buildHello();
    static QByteArray buildVariableWrite(uint16_t varId, Protocol::DataType type, const QByteArray& rawValue);
    static QByteArray buildCommand(uint16_t cmdId, const QByteArray& params = QByteArray());

    // Helper functions to pack primitive C++ types into network endian bytes
    static QByteArray packBool(bool val);
    static QByteArray packInt8(int8_t val);
    static QByteArray packUInt8(uint8_t val);
    static QByteArray packInt16(int16_t val);
    static QByteArray packUInt16(uint16_t val);
    static QByteArray packInt32(int32_t val);
    static QByteArray packUInt32(uint32_t val);
    static QByteArray packFloat(float val);
    static QByteArray packDouble(double val);
    static QByteArray packString(const std::string& str);
};

#endif // PACKETBUILDER_H
