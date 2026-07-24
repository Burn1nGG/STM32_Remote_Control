#include "VariableTable.h"

bool VariableTable::addOrUpdateVariable(const Variable& var) {
    QWriteLocker locker(&m_lock);
    m_variables[var.id] = var;
    m_variables[var.id].lastUpdated = QDateTime::currentDateTime();
    return true;
}

bool VariableTable::updateValue(uint16_t id, const VariableValue& newValue) {
    QWriteLocker locker(&m_lock);
    auto it = m_variables.find(id);
    if (it != m_variables.end()) {
        it.value().value = newValue;
        it.value().lastUpdated = QDateTime::currentDateTime();
        return true;
    }
    return false;
}

std::optional<Variable> VariableTable::getVariable(uint16_t id) const {
    QReadLocker locker(&m_lock);
    auto it = m_variables.constFind(id);
    if (it != m_variables.constEnd()) {
        return it.value();
    }
    return std::nullopt;
}

std::optional<Variable> VariableTable::getVariableByName(const QString& name) const {
    QReadLocker locker(&m_lock);
    for (auto it = m_variables.constBegin(); it != m_variables.constEnd(); ++it) {
        if (it.value().name.compare(name, Qt::CaseInsensitive) == 0) {
            return it.value();
        }
    }
    return std::nullopt;
}

std::vector<Variable> VariableTable::getAllVariables() const {
    QReadLocker locker(&m_lock);
    std::vector<Variable> result;
    result.reserve(m_variables.size());
    for (auto it = m_variables.constBegin(); it != m_variables.constEnd(); ++it) {
        result.push_back(it.value());
    }
    return result;
}

bool VariableTable::removeVariable(uint16_t id) {
    QWriteLocker locker(&m_lock);
    return m_variables.remove(id) > 0;
}

void VariableTable::clear() {
    QWriteLocker locker(&m_lock);
    m_variables.clear();
}

size_t VariableTable::count() const {
    QReadLocker locker(&m_lock);
    return static_cast<size_t>(m_variables.size());
}

bool VariableTable::contains(uint16_t id) const {
    QReadLocker locker(&m_lock);
    return m_variables.contains(id);
}
