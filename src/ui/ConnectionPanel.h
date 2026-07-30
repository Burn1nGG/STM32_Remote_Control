#ifndef CONNECTIONPANEL_H
#define CONNECTIONPANEL_H

#include <QWidget>
#include <QLineEdit>
#include <QSpinBox>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QCheckBox>
#include <QTimer>

class ConnectionPanel : public QWidget {
    Q_OBJECT

public:
    explicit ConnectionPanel(QWidget* parent = nullptr);

    QString selectedAddress() const;
    uint16_t selectedPort() const;
    bool ngrokEnabled() const;
    QString ngrokAuthToken() const;
    QString ngrokRegion() const;

    void setServerStatus(bool running, const QString& host, uint16_t port);
    void setNgrokConfig(bool enabled, const QString& authToken, const QString& region);
    void setClientStatus(bool connected, const QString& clientIp = QString(), uint16_t clientPort = 0);
    void triggerActivityLed();

signals:
    void startServerRequested(QString ip, uint16_t port);
    void startLocalBridgeRequested(QString host, uint16_t port);
    void stopServerRequested();

private slots:
    void onToggleServerClicked();
    void onActivityTimerTimeout();

private:
    QComboBox* m_ipComboBox{nullptr};
    QSpinBox* m_portSpinBox{nullptr};
    QLineEdit* m_bridgeHostEdit{nullptr};
    QSpinBox* m_bridgePortSpinBox{nullptr};
    QCheckBox* m_enableNgrokCheckBox{nullptr};
    QLineEdit* m_ngrokAuthTokenEdit{nullptr};
    QComboBox* m_ngrokRegionComboBox{nullptr};
    QPushButton* m_toggleServerBtn{nullptr};

    QLabel* m_serverStatusLed{nullptr};
    QLabel* m_serverStatusLabel{nullptr};

    QLabel* m_clientStatusLed{nullptr};
    QLabel* m_clientStatusLabel{nullptr};

    QLabel* m_activityLed{nullptr};
    QLabel* m_activityLabel{nullptr};

    QTimer* m_activityTimer{nullptr};
    bool m_isServerRunning{false};

    void setupUi();
    void populateNetworkInterfaces();
    void setLedState(QLabel* led, const QString& colorHex);
};

#endif // CONNECTIONPANEL_H
