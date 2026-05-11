#pragma once

#include <QObject>
#include <QString>
#include <QFile>
#include <QTextStream>
#include <QMutex>
#include <QDateTime>
#include <memory>
#include <functional>

// ─────────────────────────────────────────────────────────────────────────────
// Logger — thread-safe singleton logger with file + signal output
//
// Design:
//   - Singleton via getInstance()
//   - QMutex-protected writes (safe from worker threads)
//   - Emits logMessage() signal so the UI can subscribe without polling
//   - Writes to logs/recovery_<timestamp>.log
//   - Five severity levels: DEBUG, INFO, WARN, ERROR, FORENSIC
//
// Usage:
//   LOG_INFO("Opened device /dev/sda");
//   LOG_FORENSIC("SHA256: abc123...");
// ─────────────────────────────────────────────────────────────────────────────

enum class LogLevel {
    DEBUG   = 0,
    INFO    = 1,
    WARN    = 2,
    ERROR   = 3,
    FORENSIC = 4   // immutable audit trail entries
};

struct LogEntry {
    QDateTime   timestamp;
    LogLevel    level;
    QString     category;
    QString     message;
    QString     threadId;
};

class Logger : public QObject
{
    Q_OBJECT

public:
    static Logger& instance();

    // Disable copy/move — singleton
    Logger(const Logger&)            = delete;
    Logger& operator=(const Logger&) = delete;
    Logger(Logger&&)                 = delete;
    Logger& operator=(Logger&&)      = delete;

    void log(LogLevel level, const QString& category, const QString& message);

    // Convenience wrappers
    void debug   (const QString& msg, const QString& cat = "CORE");
    void info    (const QString& msg, const QString& cat = "CORE");
    void warn    (const QString& msg, const QString& cat = "CORE");
    void error   (const QString& msg, const QString& cat = "CORE");
    void forensic(const QString& msg, const QString& cat = "FORENSIC");

    void setMinLevel(LogLevel level);
    void setLogDirectory(const QString& dir);

    QVector<LogEntry> recentEntries(int count = 200) const;

signals:
    // Emitted on the logger's thread — connect with Qt::QueuedConnection from UI
    void logMessage(const LogEntry& entry);

private:
    explicit Logger(QObject* parent = nullptr);
    ~Logger();

    void openLogFile();
    QString levelString(LogLevel level) const;
    QString formatEntry(const LogEntry& entry) const;

    mutable QMutex      m_mutex;
    QFile               m_logFile;
    QTextStream         m_stream;
    LogLevel            m_minLevel{LogLevel::DEBUG};
    QString             m_logDir{"logs"};
    QVector<LogEntry>   m_buffer;       // in-memory ring buffer (last 1000)
    static constexpr int kBufferMax = 1000;
};

// ─── Convenience macros ───────────────────────────────────────────────────────
#define LOG_DEBUG(msg)    Logger::instance().debug   (msg)
#define LOG_INFO(msg)     Logger::instance().info    (msg)
#define LOG_WARN(msg)     Logger::instance().warn    (msg)
#define LOG_ERROR(msg)    Logger::instance().error   (msg)
#define LOG_FORENSIC(msg) Logger::instance().forensic(msg)

#define LOG_DEBUG_CAT(cat, msg)    Logger::instance().debug   (msg, cat)
#define LOG_INFO_CAT(cat, msg)     Logger::instance().info    (msg, cat)
#define LOG_WARN_CAT(cat, msg)     Logger::instance().warn    (msg, cat)
#define LOG_ERROR_CAT(cat, msg)    Logger::instance().error   (msg, cat)
