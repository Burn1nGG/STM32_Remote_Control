#ifndef PACKETPARSER_H
#define PACKETPARSER_H

#include "Protocol.h"
#include <QByteArray>
#include <vector>

class PacketParser {
public:
    PacketParser() = default;

    // Append new incoming bytes to the parser buffer and extract all complete packets
    std::vector<Protocol::Packet> appendData(const QByteArray& data);

    // Clear internal parsing buffer
    void clear();

    // Get current buffer size (useful for telemetry/debugging)
    size_t bufferSize() const;

private:
    QByteArray m_buffer;

    // Helper parser logic
    bool parseSinglePacket(Protocol::Packet& outPacket);
};

#endif // PACKETPARSER_H
