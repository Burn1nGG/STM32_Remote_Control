#include "VariableTableView.h"
#include "VariableEditor.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>

VariableTableView::VariableTableView(VariableModel* model, QWidget* parent)
    : QWidget(parent)
    , m_model(model)
{
    setupUi();
}

void VariableTableView::setupUi() {
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(5, 5, 5, 5);

    // Top Filter Bar
    QHBoxLayout* filterLayout = new QHBoxLayout();

    m_searchLineEdit = new QLineEdit(this);
    m_searchLineEdit->setPlaceholderText(tr("🔍 Search by Name or ID..."));
    m_searchLineEdit->setClearButtonEnabled(true);
    connect(m_searchLineEdit, &QLineEdit::textChanged, this, &VariableTableView::onSearchTextChanged);

    m_typeFilterCombo = new QComboBox(this);
    m_typeFilterCombo->addItem(tr("All Types"), -1);
    m_typeFilterCombo->addItem("bool", static_cast<int>(Protocol::DataType::Bool));
    m_typeFilterCombo->addItem("int8", static_cast<int>(Protocol::DataType::Int8));
    m_typeFilterCombo->addItem("uint8", static_cast<int>(Protocol::DataType::UInt8));
    m_typeFilterCombo->addItem("int16", static_cast<int>(Protocol::DataType::Int16));
    m_typeFilterCombo->addItem("uint16", static_cast<int>(Protocol::DataType::UInt16));
    m_typeFilterCombo->addItem("int32", static_cast<int>(Protocol::DataType::Int32));
    m_typeFilterCombo->addItem("uint32", static_cast<int>(Protocol::DataType::UInt32));
    m_typeFilterCombo->addItem("float", static_cast<int>(Protocol::DataType::Float));
    m_typeFilterCombo->addItem("double", static_cast<int>(Protocol::DataType::Double));
    m_typeFilterCombo->addItem("string", static_cast<int>(Protocol::DataType::String));
    connect(m_typeFilterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &VariableTableView::onTypeFilterChanged);

    m_editBtn = new QPushButton(tr("✏ Edit Variable"), this);
    m_editBtn->setStyleSheet("QPushButton { background-color: #1565c0; color: white; font-weight: bold; border-radius: 4px; padding: 5px 12px; }");
    connect(m_editBtn, &QPushButton::clicked, this, &VariableTableView::onEditButtonClicked);

    filterLayout->addWidget(m_searchLineEdit, 3);
    filterLayout->addWidget(m_typeFilterCombo, 1);
    filterLayout->addWidget(m_editBtn, 0);

    // Proxy Model for Sorting & Searching
    m_proxyModel = new QSortFilterProxyModel(this);
    m_proxyModel->setSourceModel(m_model);
    m_proxyModel->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_proxyModel->setFilterKeyColumn(-1); // Search all columns

    // Table View
    m_tableView = new QTableView(this);
    m_tableView->setModel(m_proxyModel);
    m_tableView->setSortingEnabled(true);
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableView->setAlternatingRowColors(true);
    m_tableView->horizontalHeader()->setStretchLastSection(true);
    m_tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_tableView->verticalHeader()->setVisible(false);

    m_tableView->setColumnWidth(VariableModel::ColId, 60);
    m_tableView->setColumnWidth(VariableModel::ColName, 150);
    m_tableView->setColumnWidth(VariableModel::ColType, 90);
    m_tableView->setColumnWidth(VariableModel::ColValue, 130);

    connect(m_tableView, &QTableView::doubleClicked, this, &VariableTableView::onDoubleClicked);

    mainLayout->addLayout(filterLayout);
    mainLayout->addWidget(m_tableView);
}

void VariableTableView::onSearchTextChanged(const QString& text) {
    m_proxyModel->setFilterFixedString(text);
}

void VariableTableView::onTypeFilterChanged(int index) {
    Q_UNUSED(index);
    int typeVal = m_typeFilterCombo->currentData().toInt();
    if (typeVal == -1) {
        m_proxyModel->setFilterFixedString(m_searchLineEdit->text());
    } else {
        QString typeName = m_typeFilterCombo->currentText();
        m_proxyModel->setFilterKeyColumn(VariableModel::ColType);
        m_proxyModel->setFilterFixedString(typeName);
    }
}

void VariableTableView::onDoubleClicked(const QModelIndex& index) {
    if (!index.isValid()) return;
    editVariableAtRow(index.row());
}

void VariableTableView::onEditButtonClicked() {
    QModelIndex curIndex = m_tableView->currentIndex();
    if (!curIndex.isValid()) {
        QMessageBox::information(this, tr("Select Variable"), tr("Please select a variable row from the table to edit."));
        return;
    }
    editVariableAtRow(curIndex.row());
}

void VariableTableView::editVariableAtRow(int proxyRow) {
    QModelIndex proxyIdx = m_proxyModel->index(proxyRow, 0);
    QModelIndex sourceIdx = m_proxyModel->mapToSource(proxyIdx);

    const Variable* var = m_model->variableAt(sourceIdx.row());
    if (!var) return;

    if (var->readOnly) {
        QMessageBox::warning(this, tr("Read-Only Variable"),
                             tr("Variable '%1' is Read-Only and cannot be modified.").arg(var->name));
        return;
    }

    VariableEditor dlg(*var, this);
    if (dlg.exec() == QDialog::Accepted) {
        QString newValStr = dlg.newValueString();
        emit variableWriteRequested(var->id, newValStr);
    }
}
