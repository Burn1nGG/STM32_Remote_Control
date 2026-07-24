#include <QTest>
#include "PacketBuilder.h"
#include "Crc16.h"

class TestPacketBuilder : public QObject {
    Q_OBJECT

private slots:
    void testHeartbeatPacket() {
        QByteArray pkt = PacketBuilder::buildHeartbeat();
        QVERIFY(pkt.size() >= 9);

        // Header check
        uint8_t preamble1 = static_cast<uint8_t>(pkt[0]);
        uint8_t preamble2 = static_cast<uint8_t>(pkt[1]);
        QCOMPARE(preamble1, 0xAA);
        QCOMPARE(preamble2, 0x55);

        uint8_t type = static_cast<uint8_t>(pkt[2]);
        QCOMPARE(type, static_cast<uint8_t>(Protocol::PacketType::HEARTBEAT));
    }

    void testPackTypes() {
        QByteArray floatBytes = PacketBuilder::packFloat(12.45f);
        QCOMPARE(floatBytes.size(), 4);

        QByteArray int16Bytes = PacketBuilder::packInt16(-1234);
        QCOMPARE(int16Bytes.size(), 2);

        QByteArray strBytes = PacketBuilder::packString("TEST");
        QCOMPARE(strBytes.size(), 6); // 2 bytes len + 4 bytes string
    }
};

QTEST_MAIN(TestPacketBuilder)
#include "test_packet_builder.moc"
