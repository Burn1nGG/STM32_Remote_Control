#include <QTest>
#include "Crc16.h"

class TestCrc16 : public QObject {
    Q_OBJECT

private slots:
    void testStandardVector() {
        QByteArray testData = "123456789";
        uint16_t crc = Crc16::calculate(testData);
        // Standard CRC16-CCITT-FALSE for "123456789" is 0x29B1
        QCOMPARE(crc, 0x29B1);
    }

    void testVerification() {
        QByteArray data = "STM32RemoteControl";
        uint16_t crc = Crc16::calculate(data);
        QVERIFY(Crc16::verify(reinterpret_cast<const uint8_t*>(data.constData()), data.size(), crc));
        QVERIFY(!Crc16::verify(reinterpret_cast<const uint8_t*>(data.constData()), data.size(), crc + 1));
    }
};

QTEST_MAIN(TestCrc16)
#include "test_crc16.moc"
