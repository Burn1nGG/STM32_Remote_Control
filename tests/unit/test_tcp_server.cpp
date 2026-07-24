#include <QTest>
#include <QTcpSocket>
#include "TcpServer.h"

class TestTcpServer : public QObject {
    Q_OBJECT

private slots:
    void testServerStartStop() {
        TcpServer server;
        QVERIFY(!server.isListening());

        bool started = server.startServer("127.0.0.1", 9090);
        QVERIFY(started);
        QVERIFY(server.isListening());
        QCOMPARE(server.serverPort(), static_cast<uint16_t>(9090));

        server.stopServer();
        QVERIFY(!server.isListening());
    }

    void testPayloadFormatting() {
        QByteArray payload = QByteArray::fromHex("010203");
        QCOMPARE(TcpServer::payloadToHex(payload), QString("01 02 03"));
        QCOMPARE(TcpServer::decodePayloadText(QByteArray("SET=1\n")), QString("SET=1"));
        QCOMPARE(TcpServer::decodePayloadText(payload), QString("01 02 03"));
    }

    void testLocalPort5001IsForwardedToDt06Client() {
        TcpServer server;
        QVERIFY(server.startServer("127.0.0.1", 9091));

        QTcpSocket dt06Client;
        dt06Client.connectToHost("127.0.0.1", 9091);
        QVERIFY(dt06Client.waitForConnected(1000));

        QTcpSocket localClient;
        localClient.connectToHost("127.0.0.1", 5001);
        QVERIFY(localClient.waitForConnected(1000));

        const QByteArray payload = "hello-from-local";
        localClient.write(payload);
        QVERIFY(localClient.waitForBytesWritten(1000));

        QByteArray received;
        for (int attempt = 0; attempt < 50 && received.isEmpty(); ++attempt) {
            if (dt06Client.bytesAvailable() > 0) {
                received += dt06Client.readAll();
                if (received.contains(payload)) {
                    break;
                }
            }
            QTest::qWait(50);
        }

        QVERIFY(received.contains(payload));
    }
};

QTEST_MAIN(TestTcpServer)
#include "test_tcp_server.moc"
