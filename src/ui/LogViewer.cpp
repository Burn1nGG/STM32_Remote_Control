#include "LogViewer.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QFileDialog>
#include <QMessageBox>

LogViewer::LogViewer(Logger* logger, QWidget* parent)
    : QWidget(parent)
    , m_logger(logger)
{
    setupUi();

    if (m_logger) {
        connect(m_logger, &Logger::logAdded, this, &LogViewer::onLogAdded);
        connect(m_logger, &Logger::logsCleared, this, &LogViewer::onLogsCleared);
    }
}

void LogViewer::setupUi() {
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(5, 5, 5, 5);

    // Top Filter & Control Bar
    QHBoxLayout* topLayout = new QHBoxLayout();

    m_directionFilterCombo = new QComboBox(this);
    m_directionFilterCombo->addItem(tr("All Directions"), "ALL");
    m_directionFilterCombo->addItem("RX (Incoming)", "RX");
    m_directionFilterCombo->addItem("TX (Outgoing)", "TX");
    m_directionFilterCombo->addItem("SYS (System)", "SYS");
    connect(m_directionFilterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &LogViewer::onFilterChanged);

    m_searchLineEdit = new QLineEdit(this);
    m_searchLineEdit->setPlaceholderText(tr("🔍 Filter logs by text..."));
    m_searchLineEdit->setClearButtonEnabled(true);
    connect(m_searchLineEdit, &QLineEdit::textChanged, this, &LogViewer::onFilterChanged);

    m_clearBtn = new QPushButton(tr("🧹 Clear Logs"), this);
    connect(m_clearBtn, &QPushButton::clicked, this, &LogViewer::onClearClicked);

    m_exportBtn = new QPushButton(tr("💾 Export to CSV"), this);
    connect(m_exportBtn, &QPushButton::clicked, this, &LogViewer::onExportClicked);

    topLayout->addWidget(m_directionFilterCombo, 1);
    topLayout->addWidget(m_searchLineEdit, 3);
    topLayout->addWidget(m_clearBtn);
    topLayout->addWidget(m_exportBtn);

    // Log Table Widget
    m_tableWidget = new QTableWidget(this);
    m_tableWidget->setColumnCount(4);
    m_tableWidget->setHorizontalHeaderLabels({tr("Time"), tr("Dir"), tr("Type"), tr("Details")});
    m_tableWidget->horizontalHeader()->setStretchLastSection(true);
    m_tableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_tableWidget->verticalHeader()->setVisible(false);
    m_tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableWidget->setAlternatingRowColors(true);
    m_tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);

    m_tableWidget->setColumnWidth(0, 110);
    m_tableWidget->setColumnWidth(1, 50);
    m_tableWidget->setColumnWidth(2, 140);

    mainLayout->addLayout(topLayout);
    mainLayout->addWidget(m_tableWidget);
}

void LogViewer::onLogAdded(const LogEntry& entry) {
    if (!matchesFilter(entry)) return;
    appendEntryToTable(entry);
}

void LogViewer::appendEntryToTable(const LogEntry& entry) {
    int row = m_tableWidget->rowCount();
    m_tableWidget->insertRow(row);

    QTableWidgetItem* timeItem = new QTableWidgetItem(entry.timestamp.toString("hh:mm:ss.zzz"));
    QTableWidgetItem* dirItem = new QTableWidgetItem(entry.direction);
    QTableWidgetItem* typeItem = new QTableWidgetItem(entry.typeStr);
    QTableWidgetItem* detailsItem = new QTableWidgetItem(entry.details);

    // Color code directions
    if (entry.direction == "RX") {
        dirItem->setForeground(QColor("#4caf50")); // Green
    } else if (entry.direction == "TX") {
        dirItem->setForeground(QColor("#2196f3")); // Blue
    } else if (entry.direction == "SYS") {
        dirItem->setForeground(QColor("#ff9800")); // Orange
    }

    timeItem->setTextAlignment(Qt::AlignCenter);
    dirItem->setTextAlignment(Qt::AlignCenter);

    m_tableWidget->setItem(row, 0, timeItem);
    m_tableWidget->setItem(row, 1, dirItem);
    m_tableWidget->setItem(row, 2, typeItem);
    m_tableWidget->setItem(row, 3, detailsItem);

    // Auto scroll to latest entry
    m_tableWidget->scrollToBottom();
}

bool LogViewer::matchesFilter(const LogEntry& entry) const {
    QString filterDir = m_directionFilterCombo->currentData().toString();
    if (filterDir != "ALL" && entry.direction != filterDir) {
        return false;
    }

    QString searchText = m_searchLineEdit->text().trimmed();
    if (!searchText.isEmpty()) {
        bool match = entry.typeStr.contains(searchText, Qt::CaseInsensitive) ||
                     entry.details.contains(searchText, Qt::CaseInsensitive) ||
                     entry.direction.contains(searchText, Qt::CaseInsensitive);
        if (!match) return false;
    }

    return true;
}

void LogViewer::onFilterChanged() {
    m_tableWidget->setRowCount(0);
    if (!m_logger) return;

    for (const auto& entry : m_logger->logs()) {
        if (matchesFilter(entry)) {
            appendEntryToTable(entry);
        }
    }
}

void LogViewer::onClearClicked() {
    if (m_logger) {
        m_logger->clear();
    }
}

void LogViewer::onLogsCleared() {
    m_tableWidget->setRowCount(0);
}

void LogViewer::onExportClicked() {
    if (!m_logger || m_logger->logs().empty()) {
        QMessageBox::information(this, tr("Export Logs"), tr("Log is empty. Nothing to export."));
        return;
    }

    QString fileName = QFileDialog::getSaveFileName(this, tr("Export Exchange Logs"),
                                                    "stm32_remote_log.csv",
                                                    tr("CSV Files (*.csv);;All Files (*)"));
    if (fileName.isEmpty()) return;

    if (m_logger->exportToCsv(fileName)) {
        QMessageBox::information(this, tr("Export Successful"), tr("Logs successfully exported to:\n%1").arg(fileName));
    } else {
        QMessageBox::critical(this, tr("Export Failed"), tr("Failed to save log file."));
    }
}
