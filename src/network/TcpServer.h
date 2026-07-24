#ifndef TCPSERVER_H
#define TCPSERVER_H

#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QDateTime>
#include "Protocol.h"
#include "PacketParser.h"
#include "PacketBuilder.h"

class TcpServer : public QObject {
    Q_OBJECT

public:
    explicit TcpServer(QObject* parent = nullptr);
    ~TcpServer() override;

    bool isListening() const;
    bool isClientConnected() const;

    // Getters for Connection Info
    QString clientAddress() const;
    uint16_t clientPort() const;
    uint16_t serverPort() const;

public slots:
    // Server Control Functions
    bool startServer(const QString& addressStr, uint16_t port);
    bool startLocalBridge(const QString& host, uint16_t port);
    void stopServer();

    // Packet Transmission
    bool sendPacket(const Protocol::Packet& packet);
    bool sendRawData(const QByteArray& data);

signals:
    void serverStatusChanged(bool running, QString host, uint16_t port);
    void clientConnected(QString clientIp, uint16_t clientPort);
    void clientDisconnected();
    void packetReceived(Protocol::Packet packet);
    void packetSent(Protocol::Packet packet);
    void rawDataReceived(QByteArray data, QString decodedText, QString hexText);
    void logEvent(QString direction, QString typeStr, QString details);
    void errorOccurred(QString errorMsg);

public:
    static QString decodePayloadText(const QByteArray& data);
    static QString payloadToHex(const QByteArray& data);

private slots:
    void onNewConnection();
    void onReadyRead();
    void onClientDisconnected();
    void onSocketError(QAbstractSocket::SocketError socketError);
    void onLocalBridgeNewConnection();
    void onLocalBridgeReadyRead();
    void onLocalBridgeDisconnected();
    void onLocalBridgeError(QAbstractSocket::SocketError socketError);
    void onHeartbeatTimer();
    void checkConnectionTimeout();

private:
    QTcpServer* m_tcpServer{nullptr};
    QTcpServer* m_localBridgeServer{nullptr};
    QTcpSocket* m_clientSocket{nullptr};
    QTcpSocket* m_localBridgeSocket{nullptr};
    PacketParser m_parser;

    QTimer* m_heartbeatTimer{nullptr};
    QTimer* m_timeoutCheckTimer{nullptr};

    QDateTime m_lastActivityTime;
    uint16_t m_port{8080};
    QString m_listenAddress{"0.0.0.0"};
    uint16_t m_localBridgePort{5001};
    QString m_localBridgeHost{"127.0.0.1"};

    void setupTimers();
    void cleanupClientSocket();
    void cleanupLocalBridgeSocket();
};

#endif // TCPSERVER_H
