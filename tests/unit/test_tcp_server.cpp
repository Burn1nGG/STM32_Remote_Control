#include <QTest>
#include <QTcpSocket>
#include <QEventLoop>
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

    void testSendRawDataToConnectedClient() {
        TcpServer server;
        QVERIFY(server.startServer("127.0.0.1", 9092));

        QTcpSocket dt06Client;
        dt06Client.connectToHost("127.0.0.1", 9092);
        QVERIFY(dt06Client.waitForConnected(1000));
        QTRY_VERIFY(server.isClientConnected());

        const QByteArray payload = "message-from-app";
        QVERIFY(server.sendRawData(payload));

        QByteArray received;
        QEventLoop loop;
        QTimer timer;
        timer.setSingleShot(true);
        connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);
        connect(&dt06Client, &QTcpSocket::readyRead, &loop, [&]() {
            received += dt06Client.readAll();
            if (received.contains(payload)) {
                loop.quit();
            }
        });

        timer.start(1000);
        loop.exec();

        QVERIFY(received.contains(payload));
    }

    void testCustomLocalBridgePortIsOpened() {
        TcpServer server;
        QVERIFY(server.startLocalBridge("127.0.0.1", 9093));

        QTcpSocket bridgeClient;
        bridgeClient.connectToHost("127.0.0.1", 9093);
        QVERIFY(bridgeClient.waitForConnected(1000));
    }

    void testNgrokEndpointParsing() {
        QString host;
        uint16_t port = 0;

        QVERIFY(TcpServer::parseNgrokEndpoint("tcp://0.tcp.ngrok.io:12345", &host, &port));
        QCOMPARE(host, QString("0.tcp.ngrok.io"));
        QCOMPARE(port, static_cast<uint16_t>(12345));

        QVERIFY(TcpServer::parseNgrokEndpoint("url=tcp://1.tcp.ngrok.io:54321", &host, &port));
        QCOMPARE(host, QString("1.tcp.ngrok.io"));
        QCOMPARE(port, static_cast<uint16_t>(54321));
    }

    void testLocalPort5001IsForwardedToDt06Client() {
        TcpServer server;
        QVERIFY(server.startServer("127.0.0.1", 9091));
        QVERIFY(server.startLocalBridge("127.0.0.1", 5001));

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
        QEventLoop loop;
        QTimer timer;
        timer.setSingleShot(true);
        connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);
        connect(&dt06Client, &QTcpSocket::readyRead, &loop, [&]() {
            received += dt06Client.readAll();
            if (received.contains(payload)) {
                loop.quit();
            }
        });

        timer.start(1000);
        loop.exec();

        QVERIFY(received.contains(payload));
    }
};

QTEST_MAIN(TestTcpServer)
#include "test_tcp_server.moc"
