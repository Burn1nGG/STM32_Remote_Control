#include "Logger.h"
#include <QFile>
#include <QTextStream>

Logger::Logger(QObject* parent)
    : QObject(parent)
{
}

void Logger::addLog(const QString& direction, const QString& typeStr, const QString& details) {
    LogEntry entry;
    entry.timestamp = QDateTime::currentDateTime();
    entry.direction = direction;
    entry.typeStr = typeStr;
    entry.details = details;

    m_entries.push_back(entry);

    if (m_entries.size() > m_maxEntries) {
        m_entries.erase(m_entries.begin());
    }

    emit logAdded(entry);
}

void Logger::clear() {
    m_entries.clear();
    emit logsCleared();
}

bool Logger::exportToCsv(const QString& filePath) const {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }

    QTextStream out(&file);
    out << "Timestamp,Direction,Type,Details\n";

    for (const auto& entry : m_entries) {
        out << "\"" << entry.timestamp.toString("yyyy-MM-dd hh:mm:ss.zzz") << "\","
            << "\"" << entry.direction << "\","
            << "\"" << entry.typeStr << "\","
            << "\"" << entry.details << "\"\n";
    }

    file.close();
    return true;
}

std::vector<LogEntry> Logger::logs() const {
    return m_entries;
}
