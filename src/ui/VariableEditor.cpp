#include "VariableEditor.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QMessageBox>

VariableEditor::VariableEditor(const Variable& var, QWidget* parent)
    : QDialog(parent)
    , m_variable(var)
{
    setWindowTitle(tr("Edit Variable: %1 (ID=%2)").arg(var.name).arg(var.id));
    setMinimumWidth(360);
    setModal(true);

    setupUi();
}

void VariableEditor::setupUi() {
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    QFormLayout* formLayout = new QFormLayout();

    formLayout->addRow(tr("ID:"), new QLabel(QString::number(m_variable.id), this));
    formLayout->addRow(tr("Name:"), new QLabel(m_variable.name, this));
    formLayout->addRow(tr("Type:"), new QLabel(Protocol::dataTypeToString(m_variable.type), this));

    if (m_variable.type == Protocol::DataType::Bool) {
        m_boolCheckBox = new QCheckBox(tr("Enabled (true)"), this);
        bool curBool = std::get<bool>(m_variable.value);
        m_boolCheckBox->setChecked(curBool);
        formLayout->addRow(tr("New Value:"), m_boolCheckBox);
    } else {
        m_valueLineEdit = new QLineEdit(this);
        m_valueLineEdit->setText(m_variable.valueToString());
        formLayout->addRow(tr("New Value:"), m_valueLineEdit);
    }

    m_errorLabel = new QLabel(this);
    m_errorLabel->setStyleSheet("QLabel { color: #f44336; font-weight: bold; }");
    m_errorLabel->hide();

    QHBoxLayout* btnLayout = new QHBoxLayout();
    QPushButton* cancelBtn = new QPushButton(tr("Cancel"), this);
    QPushButton* saveBtn = new QPushButton(tr("Send Write Command"), this);
    saveBtn->setStyleSheet("QPushButton { background-color: #1976d2; color: white; font-weight: bold; padding: 6px 14px; }");

    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(saveBtn, &QPushButton::clicked, this, &VariableEditor::onAcceptClicked);

    btnLayout->addStretch();
    btnLayout->addWidget(cancelBtn);
    btnLayout->addWidget(saveBtn);

    mainLayout->addLayout(formLayout);
    mainLayout->addWidget(m_errorLabel);
    mainLayout->addSpacing(10);
    mainLayout->addLayout(btnLayout);
}

void VariableEditor::onAcceptClicked() {
    QString valStr = newValueString();

    bool ok = false;
    Variable::stringToValue(m_variable.type, valStr, &ok);

    if (!ok) {
        m_errorLabel->setText(tr("Invalid input string for type %1").arg(Protocol::dataTypeToString(m_variable.type)));
        m_errorLabel->show();
        return;
    }

    accept();
}

QString VariableEditor::newValueString() const {
    if (m_variable.type == Protocol::DataType::Bool) {
        return m_boolCheckBox->isChecked() ? "true" : "false";
    }
    return m_valueLineEdit ? m_valueLineEdit->text().trimmed() : QString();
}
