#ifndef SETTINGSMANAGER_H
#define SETTINGSMANAGER_H

#include <QSettings>
#include <QString>
#include <QByteArray>

class SettingsManager {
public:
    static SettingsManager& instance();

    void setServerAddress(const QString& address);
    QString serverAddress() const;

    void setServerPort(uint16_t port);
    uint16_t serverPort() const;

    void setWindowGeometry(const QByteArray& geometry);
    QByteArray windowGeometry() const;

    void setWindowState(const QByteArray& state);
    QByteArray windowState() const;

    void setSplitterState(const QByteArray& state);
    QByteArray splitterState() const;

    void setNgrokEnabled(bool enabled);
    bool ngrokEnabled() const;

    void setNgrokAuthToken(const QString& token);
    QString ngrokAuthToken() const;

    void setNgrokRegion(const QString& region);
    QString ngrokRegion() const;

private:
    SettingsManager();
    QSettings m_settings;
};

#endif // SETTINGSMANAGER_H
