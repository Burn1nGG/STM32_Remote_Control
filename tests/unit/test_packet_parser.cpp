#include <QTest>
#include "PacketParser.h"
#include "PacketBuilder.h"

class TestPacketParser : public QObject {
    Q_OBJECT

private slots:
    void testValidStreamParsing() {
        QByteArray validPkt = PacketBuilder::buildPacket(Protocol::PacketType::VARIABLE_UPDATE, 1, PacketBuilder::packFloat(12.45f));

        PacketParser parser;
        auto packets = parser.appendData(validPkt);
        QCOMPARE(packets.size(), 1);
        QCOMPARE(packets[0].varId, 1);
        QCOMPARE(static_cast<uint8_t>(packets[0].type), static_cast<uint8_t>(Protocol::PacketType::VARIABLE_UPDATE));
    }

    void testGarbageHeaderRecovery() {
        QByteArray garbage = "GARBAGE_PREFIX_12345";
        QByteArray validPkt = PacketBuilder::buildHeartbeat();
        QByteArray stream = garbage + validPkt;

        PacketParser parser;
        auto packets = parser.appendData(stream);
        QCOMPARE(packets.size(), 1);
        QCOMPARE(static_cast<uint8_t>(packets[0].type), static_cast<uint8_t>(Protocol::PacketType::HEARTBEAT));
    }

    void testPartialFraming() {
        QByteArray validPkt = PacketBuilder::buildHeartbeat();
        QByteArray part1 = validPkt.left(4);
        QByteArray part2 = validPkt.mid(4);

        PacketParser parser;
        auto pkts1 = parser.appendData(part1);
        QCOMPARE(pkts1.size(), 0);

        auto pkts2 = parser.appendData(part2);
        QCOMPARE(pkts2.size(), 1);
    }
};

QTEST_MAIN(TestPacketParser)
#include "test_packet_parser.moc"
