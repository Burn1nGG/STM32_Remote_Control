#include "ConnectionPanel.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QNetworkInterface>
#include <QStyle>
#include <QCheckBox>

ConnectionPanel::ConnectionPanel(QWidget* parent)
    : QWidget(parent)
{
    setupUi();

    m_activityTimer = new QTimer(this);
    m_activityTimer->setSingleShot(true);
    m_activityTimer->setInterval(200); // Activity LED stays lit for 200ms
    connect(m_activityTimer, &QTimer::timeout, this, &ConnectionPanel::onActivityTimerTimeout);
}

void ConnectionPanel::setupUi() {
    QHBoxLayout* mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(5, 5, 5, 5);

    QGroupBox* configGroup = new QGroupBox(tr("TCP Server Connection Panel"), this);
    QVBoxLayout* groupLayout = new QVBoxLayout(configGroup);
    configGroup->setMinimumWidth(760);

    // IP Selection
    QLabel* ipLabel = new QLabel(tr("Interface IP:"), this);
    m_ipComboBox = new QComboBox(this);
    m_ipComboBox->setEditable(true);
    populateNetworkInterfaces();

    // Port Selection
    QLabel* portLabel = new QLabel(tr("Port:"), this);
    m_portSpinBox = new QSpinBox(this);
    m_portSpinBox->setRange(1, 65535);
    m_portSpinBox->setValue(8080);

    QLabel* bridgeHostLabel = new QLabel(tr("Local bridge host:"), this);
    m_bridgeHostEdit = new QLineEdit(this);
    m_bridgeHostEdit->setText("127.0.0.1");
    m_bridgeHostEdit->setPlaceholderText(tr("e.g. 127.0.0.1 or 0.0.0.0"));

    QLabel* bridgePortLabel = new QLabel(tr("Bridge port:"), this);
    m_bridgePortSpinBox = new QSpinBox(this);
    m_bridgePortSpinBox->setRange(1, 65535);
    m_bridgePortSpinBox->setValue(5001);

    m_enableNgrokCheckBox = new QCheckBox(tr("Enable ngrok TCP tunnel"), this);
    QLabel* ngrokTokenLabel = new QLabel(tr("ngrok token:"), this);
    m_ngrokAuthTokenEdit = new QLineEdit(this);
    m_ngrokAuthTokenEdit->setEchoMode(QLineEdit::Password);
    m_ngrokAuthTokenEdit->setPlaceholderText(tr("Paste your ngrok auth token"));
    QLabel* ngrokRegionLabel = new QLabel(tr("Region:"), this);
    m_ngrokRegionComboBox = new QComboBox(this);
    m_ngrokRegionComboBox->addItems({"us", "eu", "ap", "au", "sa", "jp", "in"});

    // Start/Stop Button
    m_toggleServerBtn = new QPushButton(tr("Start Server"), this);
    m_toggleServerBtn->setStyleSheet(
        "QPushButton { background-color: #2e7d32; color: white; font-weight: bold; border-radius: 4px; padding: 6px 14px; }"
        "QPushButton:hover { background-color: #388e3c; }"
    );
    connect(m_toggleServerBtn, &QPushButton::clicked, this, &ConnectionPanel::onToggleServerClicked);

    // Indicators
    // 1. Server LED
    m_serverStatusLed = new QLabel(this);
    m_serverStatusLed->setFixedSize(14, 14);
    setLedState(m_serverStatusLed, "#d32f2f"); // Red (Stopped)
    m_serverStatusLabel = new QLabel(tr("Server Stopped"), this);

    // 2. Client LED
    m_clientStatusLed = new QLabel(this);
    m_clientStatusLed->setFixedSize(14, 14);
    setLedState(m_clientStatusLed, "#757575"); // Gray (Disconnected)
    m_clientStatusLabel = new QLabel(tr("Device Disconnected"), this);

    // 3. Activity LED
    m_activityLed = new QLabel(this);
    m_activityLed->setFixedSize(14, 14);
    setLedState(m_activityLed, "#757575"); // Off
    m_activityLabel = new QLabel(tr("Exchange Idle"), this);

    // Main controls row
    QHBoxLayout* controlsRow = new QHBoxLayout();
    controlsRow->addWidget(ipLabel);
    controlsRow->addWidget(m_ipComboBox);
    controlsRow->addSpacing(10);
    controlsRow->addWidget(portLabel);
    controlsRow->addWidget(m_portSpinBox);
    controlsRow->addSpacing(10);
    controlsRow->addWidget(m_toggleServerBtn);
    controlsRow->addStretch();

    // Local bridge row
    QHBoxLayout* bridgeRow = new QHBoxLayout();
    bridgeRow->addWidget(bridgeHostLabel);
    m_bridgeHostEdit->setFixedWidth(140);
    bridgeRow->addWidget(m_bridgeHostEdit);
    bridgeRow->addSpacing(10);
    bridgeRow->addWidget(bridgePortLabel);
    m_bridgePortSpinBox->setFixedWidth(90);
    bridgeRow->addWidget(m_bridgePortSpinBox);
    bridgeRow->addStretch();

    QHBoxLayout* ngrokRow = new QHBoxLayout();
    ngrokRow->addWidget(m_enableNgrokCheckBox);
    ngrokRow->addSpacing(10);
    ngrokRow->addWidget(ngrokTokenLabel);
    m_ngrokAuthTokenEdit->setFixedWidth(260);
    ngrokRow->addWidget(m_ngrokAuthTokenEdit);
    ngrokRow->addSpacing(10);
    ngrokRow->addWidget(ngrokRegionLabel);
    m_ngrokRegionComboBox->setFixedWidth(90);
    ngrokRow->addWidget(m_ngrokRegionComboBox);
    ngrokRow->addStretch();

    groupLayout->addLayout(controlsRow);
    groupLayout->addSpacing(6);
    groupLayout->addLayout(bridgeRow);
    groupLayout->addSpacing(6);
    groupLayout->addLayout(ngrokRow);
    groupLayout->addSpacing(12);

    // Indicator Group 1
    QHBoxLayout* ind1 = new QHBoxLayout();
    ind1->addWidget(m_serverStatusLed);
    ind1->addWidget(m_serverStatusLabel);
    groupLayout->addLayout(ind1);
    groupLayout->addSpacing(8);

    // Indicator Group 2
    QHBoxLayout* ind2 = new QHBoxLayout();
    ind2->addWidget(m_clientStatusLed);
    ind2->addWidget(m_clientStatusLabel);
    groupLayout->addLayout(ind2);
    groupLayout->addSpacing(8);

    // Indicator Group 3
    QHBoxLayout* ind3 = new QHBoxLayout();
    ind3->addWidget(m_activityLed);
    ind3->addWidget(m_activityLabel);
    groupLayout->addLayout(ind3);

    groupLayout->addStretch();
    mainLayout->addWidget(configGroup);
}

void ConnectionPanel::populateNetworkInterfaces() {
    m_ipComboBox->clear();
    m_ipComboBox->addItem("0.0.0.0 (All Interfaces)");

    const QList<QHostAddress> addresses = QNetworkInterface::allAddresses();
    for (const QHostAddress& addr : addresses) {
        if (addr.protocol() == QAbstractSocket::IPv4Protocol && !addr.isLoopback()) {
            m_ipComboBox->addItem(addr.toString());
        }
    }
    m_ipComboBox->addItem("127.0.0.1 (Localhost)");
}

void ConnectionPanel::setLedState(QLabel* led, const QString& colorHex) {
    led->setStyleSheet(QString(
        "QLabel { background-color: %1; border-radius: 7px; border: 1px solid #424242; }"
    ).arg(colorHex));
}

QString ConnectionPanel::selectedAddress() const {
    QString currentText = m_ipComboBox->currentText();
    if (currentText.startsWith("0.0.0.0")) return "0.0.0.0";
    if (currentText.startsWith("127.0.0.1")) return "127.0.0.1";
    return currentText;
}

uint16_t ConnectionPanel::selectedPort() const {
    return static_cast<uint16_t>(m_portSpinBox->value());
}

bool ConnectionPanel::ngrokEnabled() const {
    return m_enableNgrokCheckBox && m_enableNgrokCheckBox->isChecked();
}

QString ConnectionPanel::ngrokAuthToken() const {
    return m_ngrokAuthTokenEdit ? m_ngrokAuthTokenEdit->text().trimmed() : QString();
}

QString ConnectionPanel::ngrokRegion() const {
    return m_ngrokRegionComboBox ? m_ngrokRegionComboBox->currentText() : QString("us");
}

void ConnectionPanel::setNgrokConfig(bool enabled, const QString& authToken, const QString& region) {
    if (m_enableNgrokCheckBox) {
        m_enableNgrokCheckBox->setChecked(enabled);
    }
    if (m_ngrokAuthTokenEdit) {
        m_ngrokAuthTokenEdit->setText(authToken);
    }
    if (m_ngrokRegionComboBox) {
        const int index = m_ngrokRegionComboBox->findText(region);
        if (index >= 0) {
            m_ngrokRegionComboBox->setCurrentIndex(index);
        }
    }
}

void ConnectionPanel::onToggleServerClicked() {
    if (!m_isServerRunning) {
        emit startServerRequested(selectedAddress(), selectedPort());
        emit startLocalBridgeRequested(m_bridgeHostEdit->text().trimmed(),
                                        static_cast<uint16_t>(m_bridgePortSpinBox->value()));
    } else {
        emit stopServerRequested();
    }
}

void ConnectionPanel::setServerStatus(bool running, const QString& host, uint16_t port) {
    m_isServerRunning = running;
    if (running) {
        setLedState(m_serverStatusLed, "#4caf50"); // Green
        m_serverStatusLabel->setText(tr("Server Running (%1:%2)").arg(host).arg(port));
        m_toggleServerBtn->setText(tr("Stop Server"));
        m_toggleServerBtn->setStyleSheet(
            "QPushButton { background-color: #c62828; color: white; font-weight: bold; border-radius: 4px; padding: 6px 14px; }"
            "QPushButton:hover { background-color: #d32f2f; }"
        );
        m_ipComboBox->setEnabled(false);
        m_portSpinBox->setEnabled(false);
        m_bridgeHostEdit->setEnabled(false);
        m_bridgePortSpinBox->setEnabled(false);
        m_enableNgrokCheckBox->setEnabled(false);
        m_ngrokAuthTokenEdit->setEnabled(false);
        m_ngrokRegionComboBox->setEnabled(false);
    } else {
        setLedState(m_serverStatusLed, "#d32f2f"); // Red
        m_serverStatusLabel->setText(tr("Server Stopped"));
        m_toggleServerBtn->setText(tr("Start Server"));
        m_toggleServerBtn->setStyleSheet(
            "QPushButton { background-color: #2e7d32; color: white; font-weight: bold; border-radius: 4px; padding: 6px 14px; }"
            "QPushButton:hover { background-color: #388e3c; }"
        );
        m_ipComboBox->setEnabled(true);
        m_portSpinBox->setEnabled(true);
        m_bridgeHostEdit->setEnabled(true);
        m_bridgePortSpinBox->setEnabled(true);
        m_enableNgrokCheckBox->setEnabled(true);
        m_ngrokAuthTokenEdit->setEnabled(true);
        m_ngrokRegionComboBox->setEnabled(true);
        setClientStatus(false);
    }
}

void ConnectionPanel::setClientStatus(bool connected, const QString& clientIp, uint16_t clientPort) {
    if (connected) {
        setLedState(m_clientStatusLed, "#4caf50"); // Green
        m_clientStatusLabel->setText(tr("Device Connected (%1:%2)").arg(clientIp).arg(clientPort));
    } else {
        setLedState(m_clientStatusLed, "#757575"); // Gray
        m_clientStatusLabel->setText(tr("Device Disconnected"));
    }
}

void ConnectionPanel::triggerActivityLed() {
    setLedState(m_activityLed, "#2196f3"); // Blue LED blink
    m_activityLabel->setText(tr("Exchange Active"));
    m_activityTimer->start();
}

void ConnectionPanel::onActivityTimerTimeout() {
    setLedState(m_activityLed, "#757575"); // Off
    m_activityLabel->setText(tr("Exchange Idle"));
}
