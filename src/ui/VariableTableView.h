#ifndef VARIABLETABLEVIEW_H
#define VARIABLETABLEVIEW_H

#include <QWidget>
#include <QTableView>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include "VariableModel.h"

class VariableTableView : public QWidget {
    Q_OBJECT

public:
    explicit VariableTableView(VariableModel* model, QWidget* parent = nullptr);

signals:
    void variableWriteRequested(uint16_t varId, QString newValueStr);

private slots:
    void onSearchTextChanged(const QString& text);
    void onTypeFilterChanged(int index);
    void onDoubleClicked(const QModelIndex& index);
    void onEditButtonClicked();

private:
    VariableModel* m_model{nullptr};
    QSortFilterProxyModel* m_proxyModel{nullptr};

    QTableView* m_tableView{nullptr};
    QLineEdit* m_searchLineEdit{nullptr};
    QComboBox* m_typeFilterCombo{nullptr};
    QPushButton* m_editBtn{nullptr};

    void setupUi();
    void editVariableAtRow(int row);
};

#endif // VARIABLETABLEVIEW_H
