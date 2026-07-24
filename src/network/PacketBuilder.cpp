#include "PacketBuilder.h"
#include "Crc16.h"
#include <QtEndian>
#include <cstring>

QByteArray PacketBuilder::buildPacket(Protocol::PacketType type, uint16_t varId, const QByteArray& payload) {
    QByteArray packet;
    packet.reserve(static_cast<int>(Protocol::HEADER_SIZE + payload.size() + Protocol::CRC_SIZE));

    // Header: Preamble 0xAA55 (2 bytes)
    uint16_t preambleBE = qToBigEndian(Protocol::PREAMBLE);
    packet.append(reinterpret_cast<const char*>(&preambleBE), 2);

    // PacketType (1 byte)
    uint8_t typeVal = static_cast<uint8_t>(type);
    packet.append(reinterpret_cast<const char*>(&typeVal), 1);

    // VarID (2 bytes)
    uint16_t varIdBE = qToBigEndian(varId);
    packet.append(reinterpret_cast<const char*>(&varIdBE), 2);

    // PayloadSize (2 bytes)
    uint16_t payloadSizeBE = qToBigEndian(static_cast<uint16_t>(payload.size()));
    packet.append(reinterpret_cast<const char*>(&payloadSizeBE), 2);

    // Payload
    if (!payload.isEmpty()) {
        packet.append(payload);
    }

    // CRC16 calculated over Header + Payload
    uint16_t crcVal = Crc16::calculate(packet);
    uint16_t crcBE = qToBigEndian(crcVal);
    packet.append(reinterpret_cast<const char*>(&crcBE), 2);

    return packet;
}

QByteArray PacketBuilder::buildHeartbeat() {
    return buildPacket(Protocol::PacketType::HEARTBEAT, 0);
}

QByteArray PacketBuilder::buildHello() {
    return buildPacket(Protocol::PacketType::HELLO, 0);
}

QByteArray PacketBuilder::buildVariableWrite(uint16_t varId, Protocol::DataType type, const QByteArray& rawValue) {
    QByteArray payload;
    uint8_t typeVal = static_cast<uint8_t>(type);
    payload.append(reinterpret_cast<const char*>(&typeVal), 1);
    payload.append(rawValue);
    return buildPacket(Protocol::PacketType::VARIABLE_WRITE, varId, payload);
}

QByteArray PacketBuilder::buildCommand(uint16_t cmdId, const QByteArray& params) {
    return buildPacket(Protocol::PacketType::COMMAND, cmdId, params);
}

QByteArray PacketBuilder::packBool(bool val) {
    uint8_t byteVal = val ? 1 : 0;
    return QByteArray(reinterpret_cast<const char*>(&byteVal), 1);
}

QByteArray PacketBuilder::packInt8(int8_t val) {
    return QByteArray(reinterpret_cast<const char*>(&val), 1);
}

QByteArray PacketBuilder::packUInt8(uint8_t val) {
    return QByteArray(reinterpret_cast<const char*>(&val), 1);
}

QByteArray PacketBuilder::packInt16(int16_t val) {
    int16_t valBE = qToBigEndian(val);
    return QByteArray(reinterpret_cast<const char*>(&valBE), 2);
}

QByteArray PacketBuilder::packUInt16(uint16_t val) {
    uint16_t valBE = qToBigEndian(val);
    return QByteArray(reinterpret_cast<const char*>(&valBE), 2);
}

QByteArray PacketBuilder::packInt32(int32_t val) {
    int32_t valBE = qToBigEndian(val);
    return QByteArray(reinterpret_cast<const char*>(&valBE), 4);
}

QByteArray PacketBuilder::packUInt32(uint32_t val) {
    uint32_t valBE = qToBigEndian(val);
    return QByteArray(reinterpret_cast<const char*>(&valBE), 4);
}

QByteArray PacketBuilder::packFloat(float val) {
    uint32_t rawBits;
    std::memcpy(&rawBits, &val, sizeof(float));
    uint32_t bitsBE = qToBigEndian(rawBits);
    return QByteArray(reinterpret_cast<const char*>(&bitsBE), 4);
}

QByteArray PacketBuilder::packDouble(double val) {
    uint64_t rawBits;
    std::memcpy(&rawBits, &val, sizeof(double));
    uint64_t bitsBE = qToBigEndian(rawBits);
    return QByteArray(reinterpret_cast<const char*>(&bitsBE), 8);
}

QByteArray PacketBuilder::packString(const std::string& str) {
    uint16_t lenBE = qToBigEndian(static_cast<uint16_t>(str.size()));
    QByteArray bytes;
    bytes.append(reinterpret_cast<const char*>(&lenBE), 2);
    bytes.append(str.c_str(), static_cast<int>(str.size()));
    return bytes;
}
