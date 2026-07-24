#include "VariableModel.h"
#include <QColor>
#include <QFont>

VariableModel::VariableModel(VariableManager* manager, QObject* parent)
    : QAbstractTableModel(parent)
    , m_manager(manager)
{
    if (m_manager) {
        connect(m_manager, &VariableManager::variableUpdated, this, &VariableModel::onVariableUpdated);
        connect(m_manager, &VariableManager::variableAdded, this, &VariableModel::onVariableAdded);
    }
    updateCache();
}

void VariableModel::updateCache() {
    if (m_manager) {
        m_cachedVariables = m_manager->table().getAllVariables();
    }
}

int VariableModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;
    return static_cast<int>(m_cachedVariables.size());
}

int VariableModel::columnCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;
    return ColCount;
}

QVariant VariableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= static_cast<int>(m_cachedVariables.size())) {
        return QVariant();
    }

    const Variable& var = m_cachedVariables[index.row()];

    if (role == Qt::DisplayRole || role == Qt::EditRole) {
        switch (index.column()) {
            case ColId:          return var.id;
            case ColName:        return var.name;
            case ColType:        return Protocol::dataTypeToString(var.type);
            case ColValue:       return var.valueToString();
            case ColLastUpdated: return var.lastUpdated.toString("hh:mm:ss.zzz");
            default:             return QVariant();
        }
    }

    if (role == Qt::TextAlignmentRole) {
        if (index.column() == ColId || index.column() == ColType || index.column() == ColLastUpdated) {
            return static_cast<int>(Qt::AlignCenter);
        }
        if (index.column() == ColValue) {
            return static_cast<int>(Qt::AlignRight | Qt::AlignVCenter);
        }
        return static_cast<int>(Qt::AlignLeft | Qt::AlignVCenter);
    }

    if (role == Qt::ForegroundRole) {
        if (var.readOnly && index.column() == ColValue) {
            return QColor("#808080"); // Gray out read-only values
        }
    }

    return QVariant();
}

QVariant VariableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (orientation == Qt::Horizontal && role == Qt::DisplayRole) {
        switch (section) {
            case ColId:          return tr("ID");
            case ColName:        return tr("Name");
            case ColType:        return tr("Type");
            case ColValue:       return tr("Value");
            case ColLastUpdated: return tr("Updated");
            default:             return QVariant();
        }
    }
    return QVariant();
}

Qt::ItemFlags VariableModel::flags(const QModelIndex& index) const {
    if (!index.isValid()) return Qt::NoItemFlags;
    return Qt::ItemIsEnabled | Qt::ItemIsSelectable;
}

const Variable* VariableModel::variableAt(int row) const {
    if (row < 0 || row >= static_cast<int>(m_cachedVariables.size())) {
        return nullptr;
    }
    return &m_cachedVariables[row];
}

void VariableModel::refreshAll() {
    beginResetModel();
    updateCache();
    endResetModel();
}

int VariableModel::findRowById(uint16_t id) const {
    for (size_t i = 0; i < m_cachedVariables.size(); ++i) {
        if (m_cachedVariables[i].id == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void VariableModel::onVariableUpdated(uint16_t id, const Variable& var) {
    int row = findRowById(id);
    if (row >= 0) {
        m_cachedVariables[row] = var;
        QModelIndex valueIndex = createIndex(row, ColValue);
        QModelIndex timeIndex = createIndex(row, ColLastUpdated);
        emit dataChanged(valueIndex, timeIndex); // Targeted flicker-free update
    } else {
        onVariableAdded(var);
    }
}

void VariableModel::onVariableAdded(const Variable& var) {
    int row = static_cast<int>(m_cachedVariables.size());
    beginInsertRows(QModelIndex(), row, row);
    m_cachedVariables.push_back(var);
    endInsertRows();
}
