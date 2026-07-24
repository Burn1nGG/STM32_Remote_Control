#include "PacketParser.h"
#include "Crc16.h"
#include <QtEndian>

std::vector<Protocol::Packet> PacketParser::appendData(const QByteArray& data) {
    m_buffer.append(data);
    std::vector<Protocol::Packet> packets;

    Protocol::Packet packet;
    while (parseSinglePacket(packet)) {
        packets.push_back(packet);
    }

    return packets;
}

void PacketParser::clear() {
    m_buffer.clear();
}

size_t PacketParser::bufferSize() const {
    return static_cast<size_t>(m_buffer.size());
}

bool PacketParser::parseSinglePacket(Protocol::Packet& outPacket) {
    while (m_buffer.size() >= static_cast<int>(Protocol::MIN_PACKET_SIZE)) {
        // Search for magic preamble 0xAA55
        int preambleIdx = -1;
        for (int i = 0; i <= m_buffer.size() - 2; ++i) {
            uint8_t b1 = static_cast<uint8_t>(m_buffer[i]);
            uint8_t b2 = static_cast<uint8_t>(m_buffer[i + 1]);
            if (b1 == 0xAA && b2 == 0x55) {
                preambleIdx = i;
                break;
            }
        }

        // Preamble not found
        if (preambleIdx == -1) {
            // Keep last 1 byte in case preamble is split across chunks
            m_buffer.remove(0, m_buffer.size() - 1);
            return false;
        }

        // Remove unaligned bytes before preamble
        if (preambleIdx > 0) {
            m_buffer.remove(0, preambleIdx);
        }

        // Check if we have complete header
        if (m_buffer.size() < static_cast<int>(Protocol::HEADER_SIZE)) {
            return false;
        }

        // Extract header fields
        uint8_t typeVal = static_cast<uint8_t>(m_buffer[2]);
        uint16_t varIdBE = *reinterpret_cast<const uint16_t*>(m_buffer.constData() + 3);
        uint16_t varId = qFromBigEndian(varIdBE);

        uint16_t payloadLenBE = *reinterpret_cast<const uint16_t*>(m_buffer.constData() + 5);
        uint16_t payloadLen = qFromBigEndian(payloadLenBE);

        int totalFrameLength = static_cast<int>(Protocol::HEADER_SIZE + payloadLen + Protocol::CRC_SIZE);

        // Wait for full packet to arrive
        if (m_buffer.size() < totalFrameLength) {
            return false;
        }

        // Verify CRC16
        QByteArray headerAndPayload = m_buffer.left(static_cast<int>(Protocol::HEADER_SIZE + payloadLen));
        uint16_t expectedCrcBE = *reinterpret_cast<const uint16_t*>(m_buffer.constData() + Protocol::HEADER_SIZE + payloadLen);
        uint16_t expectedCrc = qFromBigEndian(expectedCrcBE);

        uint16_t actualCrc = Crc16::calculate(headerAndPayload);

        if (actualCrc != expectedCrc) {
            // Invalid CRC: remove invalid preamble to continue search
            m_buffer.remove(0, 2);
            continue;
        }

        // Valid packet parsed successfully
        outPacket.type = static_cast<Protocol::PacketType>(typeVal);
        outPacket.varId = varId;
        outPacket.payload = m_buffer.mid(static_cast<int>(Protocol::HEADER_SIZE), payloadLen);
        outPacket.crc = expectedCrc;
        outPacket.isValid = true;

        // Remove processed packet from buffer
        m_buffer.remove(0, totalFrameLength);
        return true;
    }

    return false;
}
