#include "TcpServer.h"
#include <QHostAddress>
#include <QDebug>

TcpServer::TcpServer(QObject* parent)
    : QObject(parent)
{
    m_tcpServer = new QTcpServer(this);
    connect(m_tcpServer, &QTcpServer::newConnection, this, &TcpServer::onNewConnection);

    m_localBridgeServer = new QTcpServer(this);
    connect(m_localBridgeServer, &QTcpServer::newConnection, this, &TcpServer::onLocalBridgeNewConnection);

    setupTimers();
}

TcpServer::~TcpServer() {
    stopServer();
}

void TcpServer::setupTimers() {
    m_heartbeatTimer = new QTimer(this);
    m_heartbeatTimer->setInterval(5000); // Send heartbeat every 5 seconds
    connect(m_heartbeatTimer, &QTimer::timeout, this, &TcpServer::onHeartbeatTimer);

    m_timeoutCheckTimer = new QTimer(this);
    m_timeoutCheckTimer->setInterval(2000); // Check client activity every 2 seconds
    connect(m_timeoutCheckTimer, &QTimer::timeout, this, &TcpServer::checkConnectionTimeout);
}

bool TcpServer::startServer(const QString& addressStr, uint16_t port) {
    stopServer();

    m_listenAddress = addressStr;
    m_port = port;

    QHostAddress address;
    if (addressStr.isEmpty() || addressStr == "0.0.0.0" || addressStr == "Any") {
        address = QHostAddress::Any;
    } else {
        address = QHostAddress(addressStr);
    }

    if (!m_tcpServer->listen(address, port)) {
        emit errorOccurred(tr("Failed to start TCP Server on %1:%2 - %3")
                           .arg(addressStr).arg(port).arg(m_tcpServer->errorString()));
        emit serverStatusChanged(false, addressStr, port);
        return false;
    }

    if (!startLocalBridge(m_localBridgeHost, m_localBridgePort)) {
        emit errorOccurred(tr("Local bridge startup failed; continuing with DT-06 server only"));
    }

    emit logEvent("SYS", "SERVER_START", tr("TCP Server listening on %1:%2").arg(addressStr).arg(port));
    emit serverStatusChanged(true, addressStr, port);
    return true;
}

bool TcpServer::startLocalBridge(const QString& host, uint16_t port) {
    m_localBridgeHost = host.isEmpty() ? "127.0.0.1" : host;
    m_localBridgePort = port == 0 ? 5001 : port;

    if (m_localBridgeServer->isListening()) {
        m_localBridgeServer->close();
    }

    QHostAddress address = QHostAddress::Any;
    if (m_localBridgeHost == "0.0.0.0" || m_localBridgeHost == "Any") {
        address = QHostAddress::Any;
    } else if (!m_localBridgeHost.isEmpty()) {
        address = QHostAddress(m_localBridgeHost);
    }

    if (!m_localBridgeServer->listen(address, m_localBridgePort)) {
        emit logEvent("ERR", "BRIDGE", tr("Unable to start local bridge on %1:%2 - %3")
                            .arg(m_localBridgeHost).arg(m_localBridgePort).arg(m_localBridgeServer->errorString()));
        return false;
    }

    emit logEvent("SYS", "BRIDGE", tr("Local bridge listening on %1:%2").arg(m_localBridgeHost).arg(m_localBridgePort));
    return true;
}

void TcpServer::stopServer() {
    cleanupClientSocket();
    cleanupLocalBridgeSocket();

    if (m_tcpServer->isListening()) {
        m_tcpServer->close();
        emit logEvent("SYS", "SERVER_STOP", tr("TCP Server stopped"));
        emit serverStatusChanged(false, m_listenAddress, m_port);
    }
}

bool TcpServer::isListening() const {
    return m_tcpServer && m_tcpServer->isListening();
}

bool TcpServer::isClientConnected() const {
    return m_clientSocket && m_clientSocket->isOpen() && m_clientSocket->state() != QAbstractSocket::UnconnectedState;
}

QString TcpServer::clientAddress() const {
    return isClientConnected() ? m_clientSocket->peerAddress().toString() : QString();
}

uint16_t TcpServer::clientPort() const {
    return isClientConnected() ? m_clientSocket->peerPort() : 0;
}

uint16_t TcpServer::serverPort() const {
    return m_port;
}

void TcpServer::onNewConnection() {
    QTcpSocket* newSocket = m_tcpServer->nextPendingConnection();
    if (!newSocket) return;

    // Disconnect existing client if already connected
    if (m_clientSocket) {
        emit logEvent("SYS", "DISCONNECT", tr("Closing prior client connection for new client: %1")
                                           .arg(newSocket->peerAddress().toString()));
        cleanupClientSocket();
    }

    m_clientSocket = newSocket;
    m_parser.clear();
    m_lastActivityTime = QDateTime::currentDateTime();

    connect(m_clientSocket, &QTcpSocket::readyRead, this, &TcpServer::onReadyRead);
    connect(m_clientSocket, &QTcpSocket::disconnected, this, &TcpServer::onClientDisconnected);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    connect(m_clientSocket, &QTcpSocket::errorOccurred, this, &TcpServer::onSocketError);
#endif

    m_heartbeatTimer->start();
    m_timeoutCheckTimer->start();

    QString peerIp = m_clientSocket->peerAddress().toString();
    uint16_t peerPort = m_clientSocket->peerPort();

    emit logEvent("RX", "CONNECT", tr("DT-06 connected from %1:%2").arg(peerIp).arg(peerPort));
    emit clientConnected(peerIp, peerPort);

    // Send HELLO handshake packet
    sendRawData(PacketBuilder::buildHello());
}

void TcpServer::onReadyRead() {
    if (!m_clientSocket) return;

    QByteArray incomingBytes = m_clientSocket->readAll();
    if (incomingBytes.isEmpty()) return;

    m_lastActivityTime = QDateTime::currentDateTime();

    QString decodedText = decodePayloadText(incomingBytes);
    QString hexText = payloadToHex(incomingBytes);

    emit logEvent("RX", "RAW", tr("Received %1 bytes: %2").arg(incomingBytes.size()).arg(decodedText.isEmpty() ? hexText : decodedText));
    emit rawDataReceived(incomingBytes, decodedText, hexText);

    if (m_localBridgeSocket && m_localBridgeSocket->state() == QAbstractSocket::ConnectedState) {
        m_localBridgeSocket->write(incomingBytes);
        m_localBridgeSocket->flush();
    }

    std::vector<Protocol::Packet> packets = m_parser.appendData(incomingBytes);
    for (const auto& packet : packets) {
        QString details = tr("VarID=%1, PayloadSize=%2")
                              .arg(packet.varId)
                              .arg(packet.payload.size());

        emit logEvent("RX", Protocol::packetTypeToString(packet.type), details);

        // Auto-respond to Heartbeat
        if (packet.type == Protocol::PacketType::HEARTBEAT) {
            sendRawData(PacketBuilder::buildHeartbeat());
        }

        emit packetReceived(packet);
    }
}

void TcpServer::onClientDisconnected() {
    emit logEvent("RX", "DISCONNECT", tr("DT-06 client disconnected"));
    cleanupClientSocket();
    emit clientDisconnected();
}

void TcpServer::onLocalBridgeNewConnection() {
    if (m_localBridgeSocket) {
        emit logEvent("SYS", "BRIDGE", tr("Closing prior local bridge client connection"));
        cleanupLocalBridgeSocket();
    }

    m_localBridgeSocket = m_localBridgeServer->nextPendingConnection();
    if (!m_localBridgeSocket) {
        return;
    }

    connect(m_localBridgeSocket, &QTcpSocket::readyRead, this, &TcpServer::onLocalBridgeReadyRead);
    connect(m_localBridgeSocket, &QTcpSocket::disconnected, this, &TcpServer::onLocalBridgeDisconnected);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    connect(m_localBridgeSocket, &QTcpSocket::errorOccurred, this, &TcpServer::onLocalBridgeError);
#endif

    QString peerIp = m_localBridgeSocket->peerAddress().toString();
    quint16 peerPort = m_localBridgeSocket->peerPort();
    emit logEvent("RX", "BRIDGE_CONNECT", tr("Local bridge client connected from %1:%2").arg(peerIp).arg(peerPort));
}

void TcpServer::onLocalBridgeReadyRead() {
    if (!m_localBridgeSocket) {
        return;
    }

    QByteArray incomingBytes = m_localBridgeSocket->readAll();
    if (incomingBytes.isEmpty()) {
        return;
    }

    emit logEvent("RX", "BRIDGE", tr("Received %1 bytes from local bridge").arg(incomingBytes.size()));

    if (isClientConnected()) {
        m_clientSocket->write(incomingBytes);
        m_clientSocket->flush();
    } else {
        emit logEvent("ERR", "BRIDGE", tr("DT-06 client not connected; dropping %1 bytes from local bridge")
                            .arg(incomingBytes.size()));
    }
}

void TcpServer::onLocalBridgeDisconnected() {
    emit logEvent("RX", "BRIDGE_DISCONNECT", tr("Local bridge client disconnected"));
    cleanupLocalBridgeSocket();
}

void TcpServer::onLocalBridgeError(QAbstractSocket::SocketError socketError) {
    Q_UNUSED(socketError);
    if (m_localBridgeSocket) {
        emit errorOccurred(tr("Local bridge socket error: %1").arg(m_localBridgeSocket->errorString()));
    }
}

void TcpServer::onSocketError(QAbstractSocket::SocketError socketError) {
    Q_UNUSED(socketError);
    if (m_clientSocket) {
        emit errorOccurred(tr("Socket Error: %1").arg(m_clientSocket->errorString()));
    }
}

void TcpServer::onHeartbeatTimer() {
    if (isClientConnected()) {
        sendRawData(PacketBuilder::buildHeartbeat());
    }
}

void TcpServer::checkConnectionTimeout() {
    if (!isClientConnected()) return;

    qint64 elapsedMs = m_lastActivityTime.msecsTo(QDateTime::currentDateTime());
    if (elapsedMs > 15000) { // 15 seconds timeout
        emit logEvent("SYS", "TIMEOUT", tr("Connection timeout (15s inactive). Closing socket."));
        cleanupClientSocket();
        emit clientDisconnected();
    }
}

bool TcpServer::sendPacket(const Protocol::Packet& packet) {
    QByteArray rawBytes = PacketBuilder::buildPacket(packet.type, packet.varId, packet.payload);
    return sendRawData(rawBytes);
}

bool TcpServer::sendRawData(const QByteArray& data) {
    if (!m_clientSocket || !m_clientSocket->isOpen() || m_clientSocket->state() == QAbstractSocket::UnconnectedState) {
        emit errorOccurred(tr("Cannot send packet: No client connected"));
        return false;
    }

    qint64 bytesWritten = m_clientSocket->write(data);
    m_clientSocket->flush();

    if (bytesWritten <= 0) {
        return false;
    }

    m_lastActivityTime = QDateTime::currentDateTime();
    return true;
}

QString TcpServer::decodePayloadText(const QByteArray& data) {
    if (data.isEmpty()) {
        return {};
    }

    for (unsigned char ch : data) {
        if (ch == '\n' || ch == '\r' || ch == '\t' || (ch >= 32 && ch <= 126)) {
            continue;
        }
        return payloadToHex(data);
    }

    return QString::fromUtf8(data).trimmed();
}

QString TcpServer::payloadToHex(const QByteArray& data) {
    if (data.isEmpty()) {
        return {};
    }
    return data.toHex(' ').toUpper();
}

void TcpServer::cleanupClientSocket() {
    m_heartbeatTimer->stop();
    m_timeoutCheckTimer->stop();

    if (m_clientSocket) {
        m_clientSocket->disconnect(this);
        m_clientSocket->abort();
        m_clientSocket->deleteLater();
        m_clientSocket = nullptr;
    }
    m_parser.clear();
}

void TcpServer::cleanupLocalBridgeSocket() {
    if (m_localBridgeSocket) {
        m_localBridgeSocket->disconnect(this);
        m_localBridgeSocket->abort();
        m_localBridgeSocket->deleteLater();
        m_localBridgeSocket = nullptr;
    }
}
