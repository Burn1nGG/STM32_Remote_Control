#include "SettingsManager.h"

SettingsManager& SettingsManager::instance() {
    static SettingsManager mgr;
    return mgr;
}

SettingsManager::SettingsManager()
    : m_settings("STM32RemoteControl", "STM32RemoteControlApp")
{
}

void SettingsManager::setServerAddress(const QString& address) {
    m_settings.setValue("Network/ServerAddress", address);
}

QString SettingsManager::serverAddress() const {
    return m_settings.value("Network/ServerAddress", "0.0.0.0").toString();
}

void SettingsManager::setServerPort(uint16_t port) {
    m_settings.setValue("Network/ServerPort", port);
}

uint16_t SettingsManager::serverPort() const {
    return static_cast<uint16_t>(m_settings.value("Network/ServerPort", 8080).toUInt());
}

void SettingsManager::setWindowGeometry(const QByteArray& geometry) {
    m_settings.setValue("UI/WindowGeometry", geometry);
}

QByteArray SettingsManager::windowGeometry() const {
    return m_settings.value("UI/WindowGeometry").toByteArray();
}

void SettingsManager::setWindowState(const QByteArray& state) {
    m_settings.setValue("UI/WindowState", state);
}

QByteArray SettingsManager::windowState() const {
    return m_settings.value("UI/WindowState").toByteArray();
}

void SettingsManager::setSplitterState(const QByteArray& state) {
    m_settings.setValue("UI/SplitterState", state);
}

QByteArray SettingsManager::splitterState() const {
    return m_settings.value("UI/SplitterState").toByteArray();
}
