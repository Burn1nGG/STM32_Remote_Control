#ifndef LOGGER_H
#define LOGGER_H

#include <QObject>
#include <QDateTime>
#include <vector>
#include <QString>

struct LogEntry {
    QDateTime timestamp;
    QString direction; // "RX", "TX", "SYS", "ERR"
    QString typeStr;
    QString details;
};

class Logger : public QObject {
    Q_OBJECT

public:
    explicit Logger(QObject* parent = nullptr);

    void addLog(const QString& direction, const QString& typeStr, const QString& details);
    void clear();
    bool exportToCsv(const QString& filePath) const;
    std::vector<LogEntry> logs() const;

signals:
    void logAdded(const LogEntry& entry);
    void logsCleared();

private:
    std::vector<LogEntry> m_entries;
    size_t m_maxEntries{5000}; // Cap entries to prevent excessive RAM usage
};

#endif // LOGGER_H
