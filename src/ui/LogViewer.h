#ifndef LOGVIEWER_H
#define LOGVIEWER_H

#include <QWidget>
#include <QTableWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include "Logger.h"

class LogViewer : public QWidget {
    Q_OBJECT

public:
    explicit LogViewer(Logger* logger, QWidget* parent = nullptr);

public slots:
    void onLogAdded(const LogEntry& entry);
    void onLogsCleared();

private slots:
    void onFilterChanged();
    void onClearClicked();
    void onExportClicked();

private:
    Logger* m_logger{nullptr};

    QTableWidget* m_tableWidget{nullptr};
    QLineEdit* m_searchLineEdit{nullptr};
    QComboBox* m_directionFilterCombo{nullptr};
    QPushButton* m_clearBtn{nullptr};
    QPushButton* m_exportBtn{nullptr};

    void setupUi();
    void appendEntryToTable(const LogEntry& entry);
    bool matchesFilter(const LogEntry& entry) const;
};

#endif // LOGVIEWER_H
