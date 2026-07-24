#ifndef VARIABLEEDITOR_H
#define VARIABLEEDITOR_H

#include <QDialog>
#include <QLineEdit>
#include <QCheckBox>
#include <QLabel>
#include <QPushButton>
#include "Variable.h"

class VariableEditor : public QDialog {
    Q_OBJECT

public:
    explicit VariableEditor(const Variable& var, QWidget* parent = nullptr);

    QString newValueString() const;

private slots:
    void onAcceptClicked();

private:
    Variable m_variable;

    QLineEdit* m_valueLineEdit{nullptr};
    QCheckBox* m_boolCheckBox{nullptr};
    QLabel* m_errorLabel{nullptr};

    void setupUi();
};

#endif // VARIABLEEDITOR_H
