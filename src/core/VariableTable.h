#ifndef VARIABLETABLE_H
#define VARIABLETABLE_H

#include "Variable.h"
#include <QReadWriteLock>
#include <QMap>
#include <vector>
#include <optional>

class VariableTable {
public:
    VariableTable() = default;

    // Thread-safe operations
    bool addOrUpdateVariable(const Variable& var);
    bool updateValue(uint16_t id, const VariableValue& newValue);
    std::optional<Variable> getVariable(uint16_t id) const;
    std::optional<Variable> getVariableByName(const QString& name) const;
    std::vector<Variable> getAllVariables() const;
    bool removeVariable(uint16_t id);
    void clear();

    size_t count() const;
    bool contains(uint16_t id) const;

private:
    mutable QReadWriteLock m_lock;
    QMap<uint16_t, Variable> m_variables;
};

#endif // VARIABLETABLE_H
