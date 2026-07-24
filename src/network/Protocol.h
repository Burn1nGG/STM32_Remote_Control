#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <cstdint>
#include <vector>
#include <string>
#include <variant>
#include <QByteArray>
#include <QDateTime>

namespace Protocol {

constexpr uint16_t PREAMBLE = 0xAA55;
constexpr size_t HEADER_SIZE = 7; // Preamble (2) + Type (1) + VarID (2) + PayloadSize (2)
constexpr size_t CRC_SIZE = 2;
constexpr size_t MIN_PACKET_SIZE = HEADER_SIZE + CRC_SIZE; // 9 bytes minimum

enum class PacketType : uint8_t {
    HELLO            = 0x01,
    HEARTBEAT        = 0x02,
    VARIABLE_UPDATE  = 0x03,
    VARIABLE_WRITE   = 0x04,
    COMMAND          = 0x05,
    COMMAND_RESPONSE = 0x06,
    ERROR            = 0x07,
    RAW_STREAM       = 0x08
};

enum class DataType : uint8_t {
    Bool   = 0x01,
    Int8   = 0x02,
    UInt8  = 0x03,
    Int16  = 0x04,
    UInt16 = 0x05,
    Int32  = 0x06,
    UInt32 = 0x07,
    Float  = 0x08,
    Double = 0x09,
    String = 0x0A
};

struct Packet {
    PacketType type{PacketType::HEARTBEAT};
    uint16_t varId{0};
    QByteArray payload;
    uint16_t crc{0};
    bool isValid{false};
};

// Helper string conversion for logging
inline const char* packetTypeToString(PacketType type) {
    switch (type) {
        case PacketType::HELLO:            return "HELLO";
        case PacketType::HEARTBEAT:        return "HEARTBEAT";
        case PacketType::VARIABLE_UPDATE:  return "VARIABLE_UPDATE";
        case PacketType::VARIABLE_WRITE:   return "VARIABLE_WRITE";
        case PacketType::COMMAND:          return "COMMAND";
        case PacketType::COMMAND_RESPONSE: return "COMMAND_RESPONSE";
        case PacketType::ERROR:            return "ERROR";
        default:                           return "UNKNOWN";
    }
}

inline const char* dataTypeToString(DataType type) {
    switch (type) {
        case DataType::Bool:   return "bool";
        case DataType::Int8:   return "int8";
        case DataType::UInt8:  return "uint8";
        case DataType::Int16:  return "int16";
        case DataType::UInt16: return "uint16";
        case DataType::Int32:  return "int32";
        case DataType::UInt32: return "uint32";
        case DataType::Float:  return "float";
        case DataType::Double: return "double";
        case DataType::String: return "string";
        default:               return "unknown";
    }
}

} // namespace Protocol

#endif // PROTOCOL_H
