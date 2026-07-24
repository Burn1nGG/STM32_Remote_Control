#include "MainWindow.h"
#include "SettingsManager.h"
#include <QVBoxLayout>
#include <QStatusBar>
#include <QCloseEvent>
#include <QMessageBox>
#include <QApplication>
#include <QGroupBox>
#include <QLabel>
#include <QVBoxLayout>
#include <QFormLayout>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    qRegisterMetaType<Protocol::Packet>("Protocol::Packet");
    qRegisterMetaType<uint16_t>("uint16_t");

    // Initialize core services
    m_logger = new Logger(this);
    m_varManager = new VariableManager(this);
    m_varModel = new VariableModel(m_varManager, this);

    // Setup Network Thread
    m_networkThread = new QThread(this);
    m_tcpServer = new TcpServer();
    m_tcpServer->moveToThread(m_networkThread);

    setupUi();
    setupDarkTheme();
    setupConnections();
    loadSettings();

    m_networkThread->start();

    statusBar()->showMessage(tr("Ready. Start the server and connect your DT-06 or internet client to the host/port."));
}

MainWindow::~MainWindow() {
    if (m_tcpServer) {
        QMetaObject::invokeMethod(m_tcpServer, "stopServer", Qt::BlockingQueuedConnection);
    }
    if (m_networkThread) {
        m_networkThread->quit();
        m_networkThread->wait();
    }
    delete m_tcpServer;
}

void MainWindow::setupUi() {
    setWindowTitle(tr("STM32 Remote Control - Windows Desktop (C++20 / Qt6)"));
    resize(1000, 700);

    QWidget* centralWidget = new QWidget(this);
    QVBoxLayout* rootLayout = new QVBoxLayout(centralWidget);
    rootLayout->setContentsMargins(5, 5, 5, 5);

    // Top Connection Panel
    m_connPanel = new ConnectionPanel(this);

    // Main Splitter (Controller Input + Log Viewer)
    m_mainSplitter = new QSplitter(Qt::Vertical, this);

    QGroupBox* inputGroup = new QGroupBox(tr("Incoming Controller Data"), this);
    QVBoxLayout* inputLayout = new QVBoxLayout(inputGroup);
    inputLayout->setContentsMargins(8, 8, 8, 8);

    QLabel* noteLabel = new QLabel(tr("The app accepts raw bytes from DT-06 or any internet client. If the payload is printable, it is shown as text; otherwise it is displayed as hexadecimal."), inputGroup);
    noteLabel->setWordWrap(true);
    noteLabel->setStyleSheet("color: #b0bec5;");

    m_lastValueLabel = new QLabel(tr("No data received yet"), inputGroup);
    m_lastValueLabel->setWordWrap(true);
    m_lastValueLabel->setStyleSheet("font-weight: bold; font-size: 14px;");

    m_lastHexLabel = new QLabel(tr("Hex: -"), inputGroup);
    m_lastHexLabel->setWordWrap(true);

    m_lastSourceLabel = new QLabel(tr("Source: waiting for connection"), inputGroup);
    m_lastSourceLabel->setWordWrap(true);

    QGroupBox* sendGroup = new QGroupBox(tr("Send to DT-06"), this);
    QVBoxLayout* sendLayout = new QVBoxLayout(sendGroup);
    sendLayout->setContentsMargins(8, 8, 8, 8);

    m_sendMessageLineEdit = new QLineEdit(sendGroup);
    m_sendMessageLineEdit->setPlaceholderText(tr("Type a message to send to the DT-06 device"));

    m_sendMessageButton = new QPushButton(tr("Send"), sendGroup);
    m_sendMessageButton->setDefault(true);

    sendLayout->addWidget(m_sendMessageLineEdit);
    sendLayout->addWidget(m_sendMessageButton);

    inputLayout->addWidget(noteLabel);
    inputLayout->addSpacing(10);
    inputLayout->addWidget(new QLabel(tr("Decoded value:"), inputGroup));
    inputLayout->addWidget(m_lastValueLabel);
    inputLayout->addSpacing(6);
    inputLayout->addWidget(new QLabel(tr("Hex bytes:"), inputGroup));
    inputLayout->addWidget(m_lastHexLabel);
    inputLayout->addSpacing(6);
    inputLayout->addWidget(new QLabel(tr("Last sender:"), inputGroup));
    inputLayout->addWidget(m_lastSourceLabel);
    inputLayout->addSpacing(10);
    inputLayout->addWidget(sendGroup);
    inputLayout->addStretch();

    m_inputPanel = inputGroup;
    m_logViewer = new LogViewer(m_logger, this);

    m_mainSplitter->addWidget(m_inputPanel);
    m_mainSplitter->addWidget(m_logViewer);
    m_mainSplitter->setStretchFactor(0, 2);
    m_mainSplitter->setStretchFactor(1, 3);

    rootLayout->addWidget(m_connPanel);
    rootLayout->addWidget(m_mainSplitter);

    setCentralWidget(centralWidget);
}

void MainWindow::setupDarkTheme() {
    qApp->setStyle("Fusion");

    QPalette darkPalette;
    darkPalette.setColor(QPalette::Window, QColor(35, 39, 46));
    darkPalette.setColor(QPalette::WindowText, QColor(220, 224, 230));
    darkPalette.setColor(QPalette::Base, QColor(25, 28, 33));
    darkPalette.setColor(QPalette::AlternateBase, QColor(32, 36, 42));
    darkPalette.setColor(QPalette::ToolTipBase, QColor(220, 224, 230));
    darkPalette.setColor(QPalette::ToolTipText, QColor(220, 224, 230));
    darkPalette.setColor(QPalette::Text, QColor(220, 224, 230));
    darkPalette.setColor(QPalette::Button, QColor(45, 51, 60));
    darkPalette.setColor(QPalette::ButtonText, QColor(220, 224, 230));
    darkPalette.setColor(QPalette::BrightText, Qt::red);
    darkPalette.setColor(QPalette::Link, QColor(42, 130, 218));
    darkPalette.setColor(QPalette::Highlight, QColor(42, 130, 218));
    darkPalette.setColor(QPalette::HighlightedText, Qt::white);
    darkPalette.setColor(QPalette::Disabled, QPalette::Text, QColor(128, 128, 128));
    darkPalette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(128, 128, 128));

    qApp->setPalette(darkPalette);

    setStyleSheet(
        "QGroupBox { font-weight: bold; border: 1px solid #454d5a; border-radius: 6px; margin-top: 6px; padding-top: 10px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 5px; color: #64b5f6; }"
        "QHeaderView::section { background-color: #2c313a; color: #b0bec5; padding: 5px; font-weight: bold; border: 1px solid #3e4451; }"
        "QTableView { gridline-color: #3e4451; border: 1px solid #3e4451; selection-background-color: #1976d2; }"
        "QTableWidget { gridline-color: #3e4451; border: 1px solid #3e4451; selection-background-color: #1976d2; }"
        "QLineEdit, QSpinBox, QComboBox { background-color: #1e2227; border: 1px solid #454d5a; border-radius: 4px; padding: 4px; color: #ffffff; }"
        "QLineEdit:focus, QSpinBox:focus, QComboBox:focus { border: 1px solid #2196f3; }"
        "QStatusBar { background-color: #1e2227; color: #b0bec5; }"
    );
}

void MainWindow::setupConnections() {
    // Connection Panel -> MainWindow
    connect(m_connPanel, &ConnectionPanel::startServerRequested, this, &MainWindow::onStartServerRequested);
    connect(m_connPanel, &ConnectionPanel::startLocalBridgeRequested, this, &MainWindow::onStartLocalBridgeRequested);
    connect(m_connPanel, &ConnectionPanel::stopServerRequested, this, &MainWindow::onStopServerRequested);
    connect(m_sendMessageButton, &QPushButton::clicked, this, &MainWindow::onSendMessageRequested);
    connect(m_sendMessageLineEdit, &QLineEdit::returnPressed, this, &MainWindow::onSendMessageRequested);

    // TcpServer -> UI & Logger
    connect(m_tcpServer, &TcpServer::serverStatusChanged, m_connPanel, &ConnectionPanel::setServerStatus);
    connect(m_tcpServer, &TcpServer::clientConnected, this, [this](QString ip, uint16_t port) {
        m_connPanel->setClientStatus(true, ip, port);
        statusBar()->showMessage(tr("DT-06 connected from %1:%2").arg(ip).arg(port));
    });
    connect(m_tcpServer, &TcpServer::clientDisconnected, this, [this]() {
        m_connPanel->setClientStatus(false);
        statusBar()->showMessage(tr("DT-06 disconnected. Listening for incoming connections..."));
    });
    connect(m_tcpServer, &TcpServer::packetReceived, this, &MainWindow::onPacketReceived);
    connect(m_tcpServer, &TcpServer::rawDataReceived, this, &MainWindow::onRawDataReceived);
    connect(m_tcpServer, &TcpServer::logEvent, this, &MainWindow::onLogEvent);
    connect(m_tcpServer, &TcpServer::errorOccurred, this, &MainWindow::onErrorOccurred);

    // VariableManager -> Logger
    connect(m_varManager, &VariableManager::errorOccurred, this, &MainWindow::onErrorOccurred);
}

void MainWindow::onStartServerRequested(const QString& ip, uint16_t port) {
    SettingsManager::instance().setServerAddress(ip);
    SettingsManager::instance().setServerPort(port);

    QMetaObject::invokeMethod(m_tcpServer, "startServer", Qt::QueuedConnection,
                              Q_ARG(QString, ip), Q_ARG(uint16_t, port));
}

void MainWindow::onStartLocalBridgeRequested(const QString& host, uint16_t port) {
    statusBar()->showMessage(tr("Starting local bridge on %1:%2").arg(host).arg(port));
    QMetaObject::invokeMethod(m_tcpServer, "startLocalBridge", Qt::QueuedConnection,
                              Q_ARG(QString, host), Q_ARG(uint16_t, port));
}

void MainWindow::onStopServerRequested() {
    QMetaObject::invokeMethod(m_tcpServer, "stopServer", Qt::QueuedConnection);
}

void MainWindow::onPacketReceived(const Protocol::Packet& packet) {
    m_connPanel->triggerActivityLed();

    if (packet.type == Protocol::PacketType::VARIABLE_UPDATE) {
        m_varManager->processPacket(packet);
    }
}

void MainWindow::onRawDataReceived(const QByteArray& payload, const QString& text, const QString& hex) {
    m_connPanel->triggerActivityLed();
    m_lastIncomingBytes = payload;
    m_lastIncomingText = text.isEmpty() ? tr("<empty payload>") : text;
    m_lastIncomingHex = hex.isEmpty() ? tr("<empty payload>") : hex;

    if (m_lastValueLabel) {
        m_lastValueLabel->setText(m_lastIncomingText);
    }
    if (m_lastHexLabel) {
        m_lastHexLabel->setText(tr("Hex: %1").arg(m_lastIncomingHex));
    }
    if (m_lastSourceLabel) {
        QString source = m_tcpServer && m_tcpServer->isClientConnected()
            ? tr("%1:%2").arg(m_tcpServer->clientAddress()).arg(m_tcpServer->clientPort())
            : tr("waiting for connection");
        m_lastSourceLabel->setText(tr("Source: %1").arg(source));
    }

    onLogEvent("RX", "RAW", tr("Stored value='%1' | Hex=%2").arg(m_lastIncomingText).arg(m_lastIncomingHex));
    statusBar()->showMessage(tr("Last payload: %1").arg(m_lastIncomingText));
}

void MainWindow::onSendMessageRequested() {
    if (!m_sendMessageLineEdit || !m_tcpServer) {
        return;
    }

    const QString message = m_sendMessageLineEdit->text().trimmed();
    if (message.isEmpty()) {
        return;
    }

    if (!m_tcpServer->isClientConnected()) {
        QMessageBox::warning(this, tr("No Connection"), tr("Cannot send message: STM32 DT-06 device is not connected."));
        return;
    }

    const QByteArray payload = message.toUtf8();
    QMetaObject::invokeMethod(m_tcpServer, "sendRawData", Qt::QueuedConnection,
                              Q_ARG(QByteArray, payload));

    m_sendMessageLineEdit->clear();
    onLogEvent("TX", "RAW", tr("Sent text to DT-06: %1").arg(message));
    m_connPanel->triggerActivityLed();
}

void MainWindow::onVariableWriteRequested(uint16_t varId, const QString& newValueStr) {
    bool ok = false;
    Protocol::Packet writePkt = m_varManager->createWriteRequest(varId, newValueStr, &ok);

    if (!ok) {
        return;
    }

    if (!m_tcpServer->isClientConnected()) {
        QMessageBox::warning(this, tr("No Connection"), tr("Cannot write variable: STM32 DT-06 device is not connected."));
        return;
    }

    // Send packet via network worker
    QMetaObject::invokeMethod(m_tcpServer, "sendPacket", Qt::QueuedConnection,
                              Q_ARG(Protocol::Packet, writePkt));

    auto varOpt = m_varManager->table().getVariable(varId);
    QString varName = varOpt.has_value() ? varOpt->name : QString::number(varId);
    onLogEvent("TX", "VARIABLE_WRITE", tr("VarID=%1 (%2) => %3").arg(varId).arg(varName).arg(newValueStr));
    m_connPanel->triggerActivityLed();
}

void MainWindow::onLogEvent(const QString& direction, const QString& typeStr, const QString& details) {
    if (m_logger) {
        m_logger->addLog(direction, typeStr, details);
    }
}

void MainWindow::onErrorOccurred(const QString& errorMsg) {
    onLogEvent("ERR", "ERROR", errorMsg);
    statusBar()->showMessage(errorMsg, 5000);
}

void MainWindow::loadSettings() {
    QByteArray geom = SettingsManager::instance().windowGeometry();
    if (!geom.isEmpty()) restoreGeometry(geom);

    QByteArray state = SettingsManager::instance().windowState();
    if (!state.isEmpty()) restoreState(state);

    QByteArray splitterState = SettingsManager::instance().splitterState();
    if (!splitterState.isEmpty()) m_mainSplitter->restoreState(splitterState);
}

void MainWindow::saveSettings() {
    SettingsManager::instance().setWindowGeometry(saveGeometry());
    SettingsManager::instance().setWindowState(saveState());
    SettingsManager::instance().setSplitterState(m_mainSplitter->saveState());
}

void MainWindow::closeEvent(QCloseEvent* event) {
    saveSettings();
    event->accept();
}
