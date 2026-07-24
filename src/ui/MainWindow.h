#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSplitter>
#include <QThread>
#include <QLineEdit>
#include <QPushButton>
#include "TcpServer.h"
#include "VariableManager.h"
#include "VariableModel.h"
#include "Logger.h"
#include "ConnectionPanel.h"
#include "LogViewer.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void onStartServerRequested(const QString& ip, uint16_t port);
    void onStartLocalBridgeRequested(const QString& host, uint16_t port);
    void onStopServerRequested();
    void onPacketReceived(const Protocol::Packet& packet);
    void onRawDataReceived(const QByteArray& data, const QString& text, const QString& hex);
    void onVariableWriteRequested(uint16_t varId, const QString& newValueStr);
    void onSendMessageRequested();
    void onLogEvent(const QString& direction, const QString& typeStr, const QString& details);
    void onErrorOccurred(const QString& errorMsg);

private:
    // Core Domain & Network Services
    TcpServer* m_tcpServer{nullptr};
    QThread* m_networkThread{nullptr};
    VariableManager* m_varManager{nullptr};
    VariableModel* m_varModel{nullptr};
    Logger* m_logger{nullptr};

    // UI Components
    ConnectionPanel* m_connPanel{nullptr};
    QWidget* m_inputPanel{nullptr};
    QLabel* m_lastValueLabel{nullptr};
    QLabel* m_lastHexLabel{nullptr};
    QLabel* m_lastSourceLabel{nullptr};
    QLineEdit* m_sendMessageLineEdit{nullptr};
    QPushButton* m_sendMessageButton{nullptr};
    LogViewer* m_logViewer{nullptr};
    QSplitter* m_mainSplitter{nullptr};
    QByteArray m_lastIncomingBytes;
    QString m_lastIncomingText;
    QString m_lastIncomingHex;

    void setupUi();
    void setupDarkTheme();
    void setupConnections();
    void loadSettings();
    void saveSettings();
};

#endif // MAINWINDOW_H
