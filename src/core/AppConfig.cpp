#include "AppConfig.h"
#include <QThread>
#include <QStandardPaths>
#include <QDir>

AppConfig& AppConfig::instance()
{
    static AppConfig inst;
    return inst;
}

AppConfig::AppConfig()
{
    const QString configDir = QStandardPaths::writableLocation(
        QStandardPaths::AppConfigLocation);
    QDir().mkpath(configDir);

    m_settings = std::make_unique<QSettings>(
        configDir + "/recoverytoo.ini",
        QSettings::IniFormat);
}

// ── Getters ───────────────────────────────────────────────────────────────────

int     AppConfig::chunkSizeMB()      const { return m_settings->value("scan/chunkSizeMB",    4).toInt(); }
int     AppConfig::threadCount()      const {
    int cores = QThread::idealThreadCount();
    return m_settings->value("scan/threadCount", qMax(1, cores - 1)).toInt();
}
bool    AppConfig::useDirectIO()      const { return m_settings->value("scan/useDirectIO",    false).toBool(); }
bool    AppConfig::deepScan()         const { return m_settings->value("scan/deepScan",        true).toBool(); }
bool    AppConfig::ext4Recovery()     const { return m_settings->value("scan/ext4Recovery",    true).toBool(); }

QString AppConfig::outputDirectory()  const {
    return m_settings->value("output/directory",
        QStandardPaths::writableLocation(QStandardPaths::HomeLocation) + "/RecoveredFiles"
    ).toString();
}
QString AppConfig::logDirectory()     const { return m_settings->value("output/logDirectory", "logs").toString(); }

QString AppConfig::theme()            const { return m_settings->value("ui/theme",            "dark").toString(); }
bool    AppConfig::showHexViewer()    const { return m_settings->value("ui/showHexViewer",     true).toBool(); }
bool    AppConfig::showSectorViewer() const { return m_settings->value("ui/showSectorViewer",  true).toBool(); }

// ── Setters ───────────────────────────────────────────────────────────────────

void AppConfig::setChunkSizeMB     (int v)          { m_settings->setValue("scan/chunkSizeMB",    v); }
void AppConfig::setThreadCount     (int v)          { m_settings->setValue("scan/threadCount",    v); }
void AppConfig::setUseDirectIO     (bool v)         { m_settings->setValue("scan/useDirectIO",    v); }
void AppConfig::setDeepScan        (bool v)         { m_settings->setValue("scan/deepScan",       v); }
void AppConfig::setExt4Recovery    (bool v)         { m_settings->setValue("scan/ext4Recovery",   v); }
void AppConfig::setOutputDirectory (const QString& v){ m_settings->setValue("output/directory",   v); }
void AppConfig::setLogDirectory    (const QString& v){ m_settings->setValue("output/logDirectory",v); }
void AppConfig::setTheme           (const QString& v){ m_settings->setValue("ui/theme",           v); }
void AppConfig::setShowHexViewer   (bool v)         { m_settings->setValue("ui/showHexViewer",    v); }
void AppConfig::setShowSectorViewer(bool v)         { m_settings->setValue("ui/showSectorViewer", v); }

void AppConfig::sync() { m_settings->sync(); }
