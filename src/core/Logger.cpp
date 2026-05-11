#include "Logger.h"

#include <QDir>
#include <QThread>
#include <QCoreApplication>
#include <iostream>

// ─────────────────────────────────────────────────────────────────────────────
// Logger implementation
// ─────────────────────────────────────────────────────────────────────────────

Logger& Logger::instance()
{
    // Guaranteed single construction in C++11+; thread-safe by standard
    static Logger inst;
    return inst;
}

Logger::Logger(QObject* parent)
    : QObject(parent)
{
    openLogFile();
}

Logger::~Logger()
{
    if (m_logFile.isOpen()) {
        m_stream.flush();
        m_logFile.close();
    }
}

void Logger::openLogFile()
{
    QDir dir;
    dir.mkpath(m_logDir);

    const QString timestamp = QDateTime::currentDateTime()
                                  .toString("yyyy-MM-dd_HH-mm-ss");
    const QString path = QString("%1/recovery_%2.log").arg(m_logDir, timestamp);

    m_logFile.setFileName(path);
    if (!m_logFile.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Append)) {
        std::cerr << "[Logger] Failed to open log file: "
                  << path.toStdString() << "\n";
        return;
    }
    m_stream.setDevice(&m_logFile);
    m_stream << "=== RecoveryToo Log Started: " << timestamp << " ===\n";
    m_stream.flush();
}

void Logger::setMinLevel(LogLevel level)
{
    QMutexLocker lock(&m_mutex);
    m_minLevel = level;
}

void Logger::setLogDirectory(const QString& dir)
{
    QMutexLocker lock(&m_mutex);
    m_logDir = dir;
    if (m_logFile.isOpen()) {
        m_stream.flush();
        m_logFile.close();
    }
    openLogFile();
}

void Logger::log(LogLevel level, const QString& category, const QString& message)
{
    QMutexLocker lock(&m_mutex);

    if (level < m_minLevel)
        return;

    LogEntry entry;
    entry.timestamp = QDateTime::currentDateTime();
    entry.level     = level;
    entry.category  = category;
    entry.message   = message;
    entry.threadId  = QString("0x%1")
                          .arg(reinterpret_cast<quintptr>(QThread::currentThread()),
                               0, 16);

    // Write to file
    if (m_logFile.isOpen()) {
        m_stream << formatEntry(entry) << "\n";
        m_stream.flush();
    }

    // Also echo to stderr for DEBUG builds
#ifdef QT_DEBUG
    std::cerr << formatEntry(entry).toStdString() << "\n";
#endif

    // Ring buffer
    if (m_buffer.size() >= kBufferMax)
        m_buffer.removeFirst();
    m_buffer.append(entry);

    // Emit signal — UI connects with Qt::QueuedConnection
    emit logMessage(entry);
}

void Logger::debug   (const QString& msg, const QString& cat) { log(LogLevel::DEBUG,    cat, msg); }
void Logger::info    (const QString& msg, const QString& cat) { log(LogLevel::INFO,     cat, msg); }
void Logger::warn    (const QString& msg, const QString& cat) { log(LogLevel::WARN,     cat, msg); }
void Logger::error   (const QString& msg, const QString& cat) { log(LogLevel::ERROR,    cat, msg); }
void Logger::forensic(const QString& msg, const QString& cat) { log(LogLevel::FORENSIC, cat, msg); }

QVector<LogEntry> Logger::recentEntries(int count) const
{
    QMutexLocker lock(&m_mutex);
    if (count >= m_buffer.size())
        return m_buffer;
    return m_buffer.mid(m_buffer.size() - count);
}

QString Logger::levelString(LogLevel level) const
{
    switch (level) {
    case LogLevel::DEBUG:    return "DEBUG   ";
    case LogLevel::INFO:     return "INFO    ";
    case LogLevel::WARN:     return "WARN    ";
    case LogLevel::ERROR:    return "ERROR   ";
    case LogLevel::FORENSIC: return "FORENSIC";
    }
    return "UNKNOWN ";
}

QString Logger::formatEntry(const LogEntry& entry) const
{
    return QString("[%1] [%2] [%3] [%4] %5")
        .arg(entry.timestamp.toString("yyyy-MM-dd HH:mm:ss.zzz"))
        .arg(levelString(entry.level))
        .arg(entry.category, -10)
        .arg(entry.threadId)
        .arg(entry.message);
}
