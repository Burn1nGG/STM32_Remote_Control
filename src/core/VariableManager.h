#ifndef VARIABLEMANAGER_H
#define VARIABLEMANAGER_H

#include <QObject>
#include "VariableTable.h"
#include "Protocol.h"

class VariableManager : public QObject {
    Q_OBJECT

public:
    explicit VariableManager(QObject* parent = nullptr);

    // Default variable initialization
    void initializeDefaultVariables();

    // Table access
    VariableTable& table();
    const VariableTable& table() const;

    // Process incoming packet from STM32
    bool processPacket(const Protocol::Packet& packet);

    // Request variable write from PC to STM32
    Protocol::Packet createWriteRequest(uint16_t varId, const QString& newStringValue, bool* ok = nullptr);

signals:
    void variableUpdated(uint16_t id, const Variable& var);
    void variableAdded(const Variable& var);
    void errorOccurred(const QString& msg);

private:
    VariableTable m_table;
};

#endif // VARIABLEMANAGER_H
