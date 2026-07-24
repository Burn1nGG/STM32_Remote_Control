#ifndef VARIABLEMODEL_H
#define VARIABLEMODEL_H

#include <QAbstractTableModel>
#include "VariableManager.h"

class VariableModel : public QAbstractTableModel {
    Q_OBJECT

public:
    enum Column {
        ColId = 0,
        ColName,
        ColType,
        ColValue,
        ColLastUpdated,
        ColCount
    };

    explicit VariableModel(VariableManager* manager, QObject* parent = nullptr);

    // QAbstractTableModel interface
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;

    // Helper functions
    const Variable* variableAt(int row) const;
    void refreshAll();

public slots:
    void onVariableUpdated(uint16_t id, const Variable& var);
    void onVariableAdded(const Variable& var);

private:
    VariableManager* m_manager{nullptr};
    std::vector<Variable> m_cachedVariables;

    void updateCache();
    int findRowById(uint16_t id) const;
};

#endif // VARIABLEMODEL_H
